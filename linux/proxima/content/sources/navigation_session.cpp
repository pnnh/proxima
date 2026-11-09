#include "navigation_session.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>

#include <quark/services/filesystem/filesystem.h>

NavigationSession::NavigationSession(QObject *parent) : QObject(parent) {
  const auto home = QString::fromStdString(quark::UserHomeDirectory());
  if (!home.isEmpty()) {
    resetTo(home);
  }
}

QString NavigationSession::currentPath() const { return m_currentPath; }

QString NavigationSession::contentKind() const { return m_contentKind; }

bool NavigationSession::webBrowsingEnabled() const {
  return m_webBrowsingEnabled;
}

void NavigationSession::setWebBrowsingEnabled(bool enabled) {
  if (m_webBrowsingEnabled == enabled) {
    return;
  }
  m_webBrowsingEnabled = enabled;
  emit webBrowsingEnabledChanged();
}

bool NavigationSession::canGoBack() const { return m_currentIndex > 0; }

bool NavigationSession::canGoForward() const {
  return m_currentIndex >= 0 && m_currentIndex < m_entries.size() - 1;
}

QString NavigationSession::lastError() const { return m_lastError; }

void NavigationSession::clearError() { setLastError({}); }

void NavigationSession::reportError(const QString &message) {
  setLastError(message);
}

void NavigationSession::setLastError(const QString &message) {
  if (m_lastError == message) {
    return;
  }
  m_lastError = message;
  emit lastErrorChanged();
}

bool NavigationSession::isHttpUrl(const QString &trimmed) {
  const auto lower = trimmed.toLower();
  return lower.startsWith(QStringLiteral("http://")) ||
         lower.startsWith(QStringLiteral("https://"));
}

QString NavigationSession::normalizeLocalPath(const QString &input) {
  QString candidate = input.trimmed();
  if (candidate.isEmpty()) {
    return candidate;
  }

  const QUrl url(candidate);
  if (url.isLocalFile()) {
    candidate = url.toLocalFile();
  } else if (candidate.startsWith(QStringLiteral("file:"),
                                   Qt::CaseInsensitive)) {
    candidate = QUrl::fromUserInput(candidate).toLocalFile();
    if (candidate.isEmpty()) {
      return input.trimmed();
    }
  }

  if (candidate.startsWith(QStringLiteral("~/"))) {
    candidate = QString::fromStdString(
      quark::ResolvePath(candidate.toStdString()));
  }

  return QDir::cleanPath(candidate);
}

bool NavigationSession::isAccessibleDirectory(const QString &path,
                                              QString *errorOut) {
  const QFileInfo info(path);
  if (!info.exists()) {
    if (errorOut) {
      *errorOut = QStringLiteral("目录不存在");
    }
    return false;
  }
  if (!info.isDir()) {
    if (errorOut) {
      *errorOut = QStringLiteral("不是有效目录");
    }
    return false;
  }
  if (!info.isReadable()) {
    if (errorOut) {
      *errorOut = QStringLiteral("无法访问该目录");
    }
    return false;
  }

  auto options = quark::filesystem::MTFileServerBusiness::SelectFilesOptions();
  options.directories = true;
  options.files = true;
  const auto result =
    quark::filesystem::MTFileServerBusiness::selectFilesVector(
      path.toStdString(), options);
  if (!result.has_value()) {
    if (errorOut) {
      *errorOut = QStringLiteral("无法访问该目录");
    }
    return false;
  }
  return true;
}

NavigationSession::ParseResult
NavigationSession::parseAddressInput(const QString &raw) const {
  ParseResult result;
  const QString trimmed = raw.trimmed();
  if (trimmed.isEmpty()) {
    result.kind = ParseKind::NoOp;
    return result;
  }

  if (isHttpUrl(trimmed)) {
    if (!m_webBrowsingEnabled) {
      result.kind = ParseKind::Reject;
      result.message = QStringLiteral("当前构建未启用网页浏览");
      return result;
    }
    const QUrl url = QUrl::fromUserInput(trimmed);
    if (!url.isValid() || url.scheme().isEmpty()) {
      result.kind = ParseKind::Reject;
      result.message = QStringLiteral("无效的网址");
      return result;
    }
    result.kind = ParseKind::NavigateWeb;
    result.uri = url.toString();
    return result;
  }

  const auto lower = trimmed.toLower();
  if (lower.contains(QStringLiteral("://"))) {
    result.kind = ParseKind::Reject;
    result.message = QStringLiteral("不支持的地址格式");
    return result;
  }

  QString candidate = normalizeLocalPath(trimmed);
  if (candidate.contains(QStringLiteral("://")) ||
      candidate.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) {
    result.kind = ParseKind::Reject;
    result.message = QStringLiteral("无法解析为本地路径");
    return result;
  }

  QString error;
  if (!isAccessibleDirectory(candidate, &error)) {
    result.kind = ParseKind::Reject;
    result.message = error;
    return result;
  }

  result.kind = ParseKind::NavigateFile;
  result.uri = candidate;
  return result;
}

bool NavigationSession::applyEntry(const HistoryEntry &entry, bool recordHistory,
                                   bool resetHistory) {
  if (entry.kind == QStringLiteral("file")) {
    QString error;
    if (!isAccessibleDirectory(entry.uri, &error)) {
      setLastError(error);
      return false;
    }
  } else if (entry.kind == QStringLiteral("web")) {
    if (!m_webBrowsingEnabled) {
      setLastError(QStringLiteral("当前构建未启用网页浏览"));
      return false;
    }
  } else {
    setLastError(QStringLiteral("未知内容类型"));
    return false;
  }

  clearError();

  if (resetHistory) {
    m_entries.clear();
    m_entries.append(entry);
    m_currentIndex = 0;
  } else if (recordHistory) {
    if (m_currentIndex >= 0 && m_currentIndex < m_entries.size() - 1) {
      m_entries = m_entries.mid(0, m_currentIndex + 1);
    }
    if (!m_entries.isEmpty() && m_currentIndex >= 0 &&
        m_entries.at(m_currentIndex).kind == entry.kind &&
        m_entries.at(m_currentIndex).uri == entry.uri) {
      // 同项，不重复追加
    } else {
      m_entries.append(entry);
      m_currentIndex = m_entries.size() - 1;
    }
  }

  const bool pathChanged = (m_currentPath != entry.uri);
  const bool kindChanged = (m_contentKind != entry.kind);
  m_suppressWebNote = true;
  m_currentPath = entry.uri;
  m_contentKind = entry.kind;
  m_suppressWebNote = false;

  if (kindChanged) {
    emit contentKindChanged();
  }
  if (pathChanged) {
    emit currentPathChanged();
  }
  emit historyChanged();
  return true;
}

bool NavigationSession::navigateTo(const QString &path) {
  HistoryEntry entry{QStringLiteral("file"), normalizeLocalPath(path)};
  return applyEntry(entry, true, false);
}

bool NavigationSession::navigateWeb(const QString &url) {
  HistoryEntry entry{QStringLiteral("web"), url.trimmed()};
  return applyEntry(entry, true, false);
}

bool NavigationSession::resetTo(const QString &path) {
  HistoryEntry entry{QStringLiteral("file"), normalizeLocalPath(path)};
  return applyEntry(entry, false, true);
}

void NavigationSession::goBack() {
  if (!canGoBack()) {
    return;
  }
  --m_currentIndex;
  const auto entry = m_entries.at(m_currentIndex);
  // 恢复展示；若失效则报错但仍切换指针
  if (entry.kind == QStringLiteral("file")) {
    QString error;
    if (!isAccessibleDirectory(entry.uri, &error)) {
      setLastError(error);
    } else {
      clearError();
    }
  } else {
    clearError();
  }
  const bool pathChanged = (m_currentPath != entry.uri);
  const bool kindChanged = (m_contentKind != entry.kind);
  m_suppressWebNote = true;
  m_currentPath = entry.uri;
  m_contentKind = entry.kind;
  m_suppressWebNote = false;
  if (kindChanged) {
    emit contentKindChanged();
  }
  if (pathChanged) {
    emit currentPathChanged();
  }
  emit historyChanged();
}

void NavigationSession::goForward() {
  if (!canGoForward()) {
    return;
  }
  ++m_currentIndex;
  const auto entry = m_entries.at(m_currentIndex);
  if (entry.kind == QStringLiteral("file")) {
    QString error;
    if (!isAccessibleDirectory(entry.uri, &error)) {
      setLastError(error);
    } else {
      clearError();
    }
  } else {
    clearError();
  }
  const bool pathChanged = (m_currentPath != entry.uri);
  const bool kindChanged = (m_contentKind != entry.kind);
  m_suppressWebNote = true;
  m_currentPath = entry.uri;
  m_contentKind = entry.kind;
  m_suppressWebNote = false;
  if (kindChanged) {
    emit contentKindChanged();
  }
  if (pathChanged) {
    emit currentPathChanged();
  }
  emit historyChanged();
}

void NavigationSession::reload() {
  if (m_currentPath.isEmpty()) {
    setLastError(QStringLiteral("当前无有效地址"));
    return;
  }
  if (m_contentKind == QStringLiteral("web")) {
    if (!m_webBrowsingEnabled) {
      setLastError(QStringLiteral("当前构建未启用网页浏览"));
      return;
    }
    clearError();
    emit webReloadRequested();
    return;
  }
  QString error;
  if (!isAccessibleDirectory(m_currentPath, &error)) {
    setLastError(error);
    return;
  }
  clearError();
  emit reloadRequested();
}

void NavigationSession::noteWebUrl(const QString &url) {
  if (m_suppressWebNote || !m_webBrowsingEnabled) {
    return;
  }
  const QString trimmed = url.trimmed();
  if (!isHttpUrl(trimmed)) {
    return;
  }
  if (m_contentKind == QStringLiteral("web") && m_currentPath == trimmed) {
    return;
  }
  navigateWeb(trimmed);
}

bool NavigationSession::submitAddress(const QString &raw) {
  const ParseResult parsed = parseAddressInput(raw);
  switch (parsed.kind) {
  case ParseKind::NoOp:
    clearError();
    return true;
  case ParseKind::Reject:
    setLastError(parsed.message);
    return false;
  case ParseKind::NavigateFile:
    return navigateTo(parsed.uri);
  case ParseKind::NavigateWeb:
    return navigateWeb(parsed.uri);
  }
  return false;
}
