#pragma once

#include "types.h"

#include <QNetworkAccessManager>
#include <QObject>
#include <QPointer>
#include <QUrl>

class QNetworkReply;

namespace mttranslate {

/**
 * 调用本地 services/translator（024）HTTP/JSON 接口的查词客户端，
 * 支持单调请求序号递增、主动取消过期请求（防乱序）与超时控制。
 */
class TranslatorClient : public QObject {
  Q_OBJECT

public:
  explicit TranslatorClient(QObject *parent = nullptr);
  ~TranslatorClient() override;

  void setBaseUrl(const QUrl &url);
  [[nodiscard]] QUrl baseUrl() const;

  void setTimeoutMs(int timeoutMs);
  [[nodiscard]] int timeoutMs() const;

  /// 发起直接查词 POST /v1/lookup {"word": ...}，返回分配的 requestId
  quint64 lookupWord(const QString &word);

  /// 发起上下文取词 POST /v1/lookup {"text": ..., "cursorOffset": ...}
  quint64 lookupContext(const QString &text, int cursorOffset);

  /// 发起健康检查 GET /health
  void checkHealth();

signals:
  void lookupFinished(const mttranslate::LookupResult &result);
  void healthChecked(bool ok);

private:
  quint64 sendLookupPayload(const QByteArray &jsonBody);

  QNetworkAccessManager m_nam;
  QUrl m_baseUrl{QStringLiteral("http://127.0.0.1:18900")};
  int m_timeoutMs{kDefaultTimeoutMs};
  quint64 m_requestSeq{0};
  QPointer<QNetworkReply> m_activeReply;
};

} // namespace mttranslate
