#include "hover_lookup_client.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QStringList>
#include <QtGlobal>

HoverLookupClient::HoverLookupClient(QString fallbackExecutable, QObject *parent)
    : QObject(parent), m_fallbackExecutable(std::move(fallbackExecutable)) {
  m_debounceTimer.setSingleShot(true);
  m_anchorTimer.setSingleShot(true);

  connect(&m_debounceTimer, &QTimer::timeout, this,
          &HoverLookupClient::onDebounceTimeout);
  connect(&m_anchorTimer, &QTimer::timeout, this,
          &HoverLookupClient::onAnchorTimeout);
}

bool HoverLookupClient::enabled() const { return m_enabled; }

void HoverLookupClient::setEnabled(bool enabled) {
  if (m_enabled == enabled) {
    return;
  }
  m_enabled = enabled;
  emit enabledChanged();

  if (m_enabled) {
    m_lastQueryKey.clear();
    m_lastSentAnchor = QRect();
    probeOrLaunchTranslator();
    if (m_hasPendingAnchor && !m_anchorTimer.isActive()) {
      m_anchorTimer.start(m_anchorThrottleMs);
    }
  } else {
    m_debounceTimer.stop();
    m_anchorTimer.stop();
    m_hasPendingHover = false;
    m_lastQueryKey.clear();
    postJson(QStringLiteral("/v1/hide"), QJsonObject{});
  }
}

QUrl HoverLookupClient::controlUrl() const { return m_controlUrl; }

void HoverLookupClient::setControlUrl(const QUrl &url) {
  if (url.isValid() && m_controlUrl != url) {
    m_controlUrl = url;
    emit controlUrlChanged();
  }
}

void HoverLookupClient::setDebounceMs(int ms) {
  if (ms >= 0) {
    m_debounceMs = ms;
  }
}

void HoverLookupClient::setAnchorThrottleMs(int ms) {
  if (ms >= 0) {
    m_anchorThrottleMs = ms;
  }
}

void HoverLookupClient::setAutoLaunchEnabled(bool on) {
  m_autoLaunchEnabled = on;
}

bool HoverLookupClient::isEffectiveText(const QString &text) {
  const QString trimmed = text.trimmed();
  if (trimmed.isEmpty()) {
    return false;
  }
  for (const QChar ch : trimmed) {
    if (!ch.isSpace() && !ch.isPunct()) {
      return true;
    }
  }
  return false;
}

QString HoverLookupClient::clipContext(const QString &text, int cursorOffset,
                                       int &outOffset, int radius) {
  if (text.isEmpty()) {
    outOffset = 0;
    return {};
  }

  const int len = text.size();
  const int safeRadius = qMax(1, radius);
  const int offset = qBound(0, cursorOffset, len);

  int start = qMax(0, offset - safeRadius);
  int end = qMin(len, offset + safeRadius);

  // 若窗口内存在换行，优先收紧到当前行范围，减少无关跨行噪声
  for (int i = offset - 1; i >= start; --i) {
    if (text.at(i) == QLatin1Char('\n') || text.at(i) == QLatin1Char('\r')) {
      start = i + 1;
      break;
    }
  }
  for (int i = offset; i < end; ++i) {
    if (text.at(i) == QLatin1Char('\n') || text.at(i) == QLatin1Char('\r')) {
      end = i;
      break;
    }
  }

  if (end < start) {
    end = start;
  }

  outOffset = offset - start;
  return text.mid(start, end - start);
}

void HoverLookupClient::reportHover(const QString &text, int cursorOffset,
                                    int globalX, int globalY,
                                    const QString &sourceType) {
  if (!m_enabled || !isEffectiveText(text)) {
    cancelHover();
    return;
  }

  int localOffset = 0;
  const QString clipped = clipContext(text, cursorOffset, localOffset, 120);
  if (!isEffectiveText(clipped)) {
    cancelHover();
    return;
  }

  // 光标位置邻近必须至少命中有效字符（非纯空白/标点间隙）
  auto isValidCharAt = [&clipped](int idx) {
    if (idx < 0 || idx >= clipped.size()) {
      return false;
    }
    const QChar ch = clipped.at(idx);
    return !ch.isSpace() && !ch.isPunct();
  };

  if (!isValidCharAt(localOffset) && !isValidCharAt(localOffset - 1)) {
    cancelHover();
    return;
  }

  const QString src =
      sourceType.isEmpty() ? QStringLiteral("text") : sourceType;
  m_pendingHover.clippedText = clipped;
  m_pendingHover.cursorOffset = localOffset;
  m_pendingHover.globalX = globalX;
  m_pendingHover.globalY = globalY;
  m_pendingHover.sourceType = src;
  m_pendingHover.queryKey =
      src + QLatin1Char('|') + clipped + QLatin1Char('|') +
      QString::number(localOffset);
  m_hasPendingHover = true;

  m_debounceTimer.start(m_debounceMs);
}

void HoverLookupClient::cancelHover() {
  m_debounceTimer.stop();
  m_hasPendingHover = false;
}

void HoverLookupClient::updateAnchor(int x, int y, int width, int height) {
  if (width <= 0 || height <= 0) {
    return;
  }
  const QRect rect(x, y, width, height);
  m_pendingAnchor = rect;
  m_hasPendingAnchor = true;

  if (!m_enabled || rect == m_lastSentAnchor) {
    return;
  }
  if (!m_anchorTimer.isActive()) {
    m_anchorTimer.start(m_anchorThrottleMs);
  }
}

void HoverLookupClient::onDebounceTimeout() {
  if (!m_enabled || !m_hasPendingHover) {
    return;
  }
  m_hasPendingHover = false;

  if (m_pendingHover.queryKey == m_lastQueryKey) {
    return;
  }
  m_lastQueryKey = m_pendingHover.queryKey;

  QJsonObject body;
  body.insert(QStringLiteral("text"), m_pendingHover.clippedText);
  body.insert(QStringLiteral("cursorOffset"), m_pendingHover.cursorOffset);
  body.insert(QStringLiteral("cursorX"), m_pendingHover.globalX);
  body.insert(QStringLiteral("cursorY"), m_pendingHover.globalY);
  body.insert(QStringLiteral("show"), true);
  if (m_hasPendingAnchor && m_pendingAnchor.isValid()) {
    QJsonObject anchorObj;
    anchorObj.insert(QStringLiteral("x"), m_pendingAnchor.x());
    anchorObj.insert(QStringLiteral("y"), m_pendingAnchor.y());
    anchorObj.insert(QStringLiteral("width"), m_pendingAnchor.width());
    anchorObj.insert(QStringLiteral("height"), m_pendingAnchor.height());
    body.insert(QStringLiteral("anchorRect"), anchorObj);
  }

  postJson(QStringLiteral("/v1/lookup"), body);
}

void HoverLookupClient::onAnchorTimeout() {
  if (!m_enabled || !m_hasPendingAnchor || !m_pendingAnchor.isValid() ||
      m_pendingAnchor == m_lastSentAnchor) {
    return;
  }

  m_lastSentAnchor = m_pendingAnchor;
  QJsonObject body;
  body.insert(QStringLiteral("x"), m_pendingAnchor.x());
  body.insert(QStringLiteral("y"), m_pendingAnchor.y());
  body.insert(QStringLiteral("width"), m_pendingAnchor.width());
  body.insert(QStringLiteral("height"), m_pendingAnchor.height());
  postJson(QStringLiteral("/v1/anchor"), body);
}

void HoverLookupClient::probeOrLaunchTranslator() {
  QUrl url = m_controlUrl;
  url.setPath(QStringLiteral("/health"));
  QNetworkRequest req(url);
  req.setTransferTimeout(600);

  QNetworkReply *reply = m_nam.get(req);
  connect(reply, &QNetworkReply::finished, this, [this, reply]() {
    const int statusCode =
        reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const bool ok =
        (reply->error() == QNetworkReply::NoError && statusCode == 200);
    reply->deleteLater();

    if (ok) {
      if (m_enabled && m_hasPendingAnchor && m_pendingAnchor.isValid()) {
        m_lastSentAnchor = QRect();
        onAnchorTimeout();
      }
      return;
    }

    if (!m_enabled || !m_autoLaunchEnabled) {
      return;
    }
    const QString exe = resolveTranslatorExecutable();
    if (!exe.isEmpty()) {
      QProcess::startDetached(exe, {});
    }
  });
}

QString HoverLookupClient::resolveTranslatorExecutable() const {
  const QString appDir = QCoreApplication::applicationDirPath();
  QStringList candidates;

#ifdef Q_OS_WIN
  candidates << QDir(appDir).filePath(QStringLiteral("MTTranslate.exe"));
#elif defined(Q_OS_MACOS)
  candidates << QDir(appDir).filePath(QStringLiteral("MTTranslate"))
             << QDir(appDir).filePath(
                    QStringLiteral("MTTranslate.app/Contents/MacOS/MTTranslate"))
             << QDir(appDir).filePath(QStringLiteral(
                    "../../../MTTranslate.app/Contents/MacOS/MTTranslate"));
#else
  candidates << QDir(appDir).filePath(QStringLiteral("MTTranslate"));
#endif

  if (!m_fallbackExecutable.isEmpty()) {
    candidates << m_fallbackExecutable;
  }

  for (const QString &candidate : std::as_const(candidates)) {
    const QFileInfo exeInfo(candidate);
    if (exeInfo.exists() && exeInfo.isFile() && exeInfo.isExecutable()) {
      return exeInfo.absoluteFilePath();
    }
  }
  return {};
}

void HoverLookupClient::postJson(const QString &path, const QJsonObject &body,
                                 int timeoutMs) {
  QUrl url = m_controlUrl;
  url.setPath(path);
  QNetworkRequest req(url);
  req.setHeader(QNetworkRequest::ContentTypeHeader,
                QStringLiteral("application/json; charset=utf-8"));
  req.setTransferTimeout(timeoutMs);

  QNetworkReply *reply =
      m_nam.post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));
  connect(reply, &QNetworkReply::finished, reply, &QObject::deleteLater);
}
