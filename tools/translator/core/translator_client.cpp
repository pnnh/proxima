#include "translator_client.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>

namespace mttranslate {

TranslatorClient::TranslatorClient(QObject *parent) : QObject(parent) {}

TranslatorClient::~TranslatorClient() {
  if (m_activeReply) {
    m_activeReply->disconnect(this);
    m_activeReply->abort();
    m_activeReply->deleteLater();
    m_activeReply.clear();
  }
}

void TranslatorClient::setBaseUrl(const QUrl &url) {
  if (url.isValid()) {
    m_baseUrl = url;
  }
}

QUrl TranslatorClient::baseUrl() const { return m_baseUrl; }

void TranslatorClient::setTimeoutMs(int timeoutMs) {
  if (timeoutMs > 0) {
    m_timeoutMs = timeoutMs;
  }
}

int TranslatorClient::timeoutMs() const { return m_timeoutMs; }

quint64 TranslatorClient::lookupWord(const QString &word) {
  QJsonObject body;
  body.insert(QStringLiteral("word"), word);
  return sendLookupPayload(QJsonDocument(body).toJson(QJsonDocument::Compact));
}

quint64 TranslatorClient::lookupContext(const QString &text, int cursorOffset) {
  QJsonObject body;
  body.insert(QStringLiteral("text"), text);
  if (cursorOffset >= 0) {
    body.insert(QStringLiteral("cursorOffset"), cursorOffset);
  }
  return sendLookupPayload(QJsonDocument(body).toJson(QJsonDocument::Compact));
}

quint64 TranslatorClient::sendLookupPayload(const QByteArray &jsonBody) {
  const quint64 reqId = ++m_requestSeq;

  // 主动中断尚未返回的旧请求，避免悬停连续触发时积压
  if (m_activeReply) {
    m_activeReply->disconnect(this);
    m_activeReply->abort();
    m_activeReply->deleteLater();
    m_activeReply.clear();
  }

  QUrl targetUrl = m_baseUrl;
  targetUrl.setPath(QStringLiteral("/v1/lookup"));

  QNetworkRequest request(targetUrl);
  request.setHeader(QNetworkRequest::ContentTypeHeader,
                    QStringLiteral("application/json; charset=utf-8"));
  request.setTransferTimeout(m_timeoutMs);

  QNetworkReply *reply = m_nam.post(request, jsonBody);
  m_activeReply = reply;

  connect(reply, &QNetworkReply::finished, this, [this, reply, reqId]() {
    if (m_activeReply == reply) {
      m_activeReply.clear();
    }
    reply->deleteLater();

    // 仅处理最新序号请求，丢弃乱序旧响应
    if (reqId != m_requestSeq) {
      return;
    }

    LookupResult result;
    result.requestId = reqId;

    const int statusCode =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QNetworkReply::NetworkError netErr = reply->error();

    if (netErr == QNetworkReply::OperationCanceledError &&
        statusCode == 0) {
      result.status = LookupStatus::ServiceUnavailable;
      result.errorDetail = QStringLiteral("timeout");
      emit lookupFinished(result);
      return;
    }

    if (netErr != QNetworkReply::NoError && statusCode == 0) {
      result.status = LookupStatus::ServiceUnavailable;
      result.errorDetail = reply->errorString();
      emit lookupFinished(result);
      return;
    }

    if (statusCode >= 500) {
      result.status = LookupStatus::ServiceUnavailable;
      result.errorDetail = QStringLiteral("HTTP %1").arg(statusCode);
      emit lookupFinished(result);
      return;
    }

    const QByteArray payload = reply->readAll();
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(payload, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
      result.status = LookupStatus::Error;
      result.errorDetail = parseError.errorString();
      emit lookupFinished(result);
      return;
    }

    const QJsonObject obj = doc.object();
    if (statusCode >= 400) {
      result.status = LookupStatus::Error;
      result.errorDetail = obj.value(QStringLiteral("message")).toString();
      if (result.errorDetail.isEmpty()) {
        result.errorDetail = QStringLiteral("HTTP %1").arg(statusCode);
      }
      emit lookupFinished(result);
      return;
    }

    const bool found = obj.value(QStringLiteral("found")).toBool(false);
    result.matchedWord = obj.value(QStringLiteral("matchedWord")).toString();
    const QJsonArray arr = obj.value(QStringLiteral("entries")).toArray();
    for (const QJsonValue &val : arr) {
      if (!val.isObject()) {
        continue;
      }
      const QJsonObject entryObj = val.toObject();
      LookupEntryView entry;
      entry.headword = entryObj.value(QStringLiteral("headword")).toString();
      entry.phonetic = entryObj.value(QStringLiteral("phonetic")).toString();
      entry.definition =
          entryObj.value(QStringLiteral("definition")).toString();
      entry.dictionary =
          entryObj.value(QStringLiteral("dictionary")).toString();
      result.entries.append(entry);
    }

    result.status = (found && !result.entries.isEmpty())
                        ? LookupStatus::Found
                        : LookupStatus::NotFound;
    emit lookupFinished(result);
  });

  return reqId;
}

void TranslatorClient::checkHealth() {
  QUrl targetUrl = m_baseUrl;
  targetUrl.setPath(QStringLiteral("/health"));

  QNetworkRequest request(targetUrl);
  request.setTransferTimeout(m_timeoutMs);
  QNetworkReply *reply = m_nam.get(request);

  connect(reply, &QNetworkReply::finished, this, [this, reply]() {
    reply->deleteLater();
    const int statusCode =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError || statusCode != 200) {
      emit healthChecked(false);
      return;
    }
    const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
    const bool ok =
        doc.isObject() &&
        doc.object().value(QStringLiteral("status")).toString() ==
            QLatin1String("ok");
    emit healthChecked(ok);
  });
}

} // namespace mttranslate
