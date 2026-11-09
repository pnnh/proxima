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

QString NavigationSession::normalizeLocalPath(const QString &input) {
  QString candidate = input.trimmed();
  if (candidate.isEmpty()) {
    return candidate;
  }

  const QUrl url(candidate);
  if (url.isLocalFile()) {
    candidate = url.toLocalFile();
  } else if (candidate.startsWith(QStringLiteral("file:"))) {
    // 非正规 file: 前缀时仍尽量剥离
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

  // 尝试列举以确认可访问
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

  const QString lower = trimmed.toLower();
  if (lower.startsWith(QStringLiteral("http://")) ||
      lower.startsWith(QStringLiteral("https://"))) {
    result.kind = ParseKind::Reject;
    result.message = QStringLiteral("请输入本地路径（本版本不支持网页浏览）");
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

  result.kind = ParseKind::Navigate;
  result.path = candidate;
  return result;
}

bool NavigationSession::setCurrentPathInternal(const QString &path,
                                               bool recordHistory,
                                               bool resetHistory) {
  QString error;
  if (!isAccessibleDirectory(path, &error)) {
    setLastError(error);
    return false;
  }

  const QString normalized = QDir::cleanPath(path);
  clearError();

  if (resetHistory) {
    m_entries.clear();
    m_entries.append(normalized);
    m_currentIndex = 0;
  } else if (recordHistory) {
    if (m_currentIndex >= 0 && m_currentIndex < m_entries.size() - 1) {
      m_entries = m_entries.mid(0, m_currentIndex + 1);
    }
    if (m_entries.isEmpty() || m_entries.last() != normalized) {
      // 若当前已在该路径且无截断需求，仍保持指针；新路径则追加
      if (!m_entries.isEmpty() && m_currentIndex >= 0 &&
          m_entries.at(m_currentIndex) == normalized) {
        // no-op history
      } else {
        m_entries.append(normalized);
        m_currentIndex = m_entries.size() - 1;
      }
    } else {
      m_currentIndex = m_entries.size() - 1;
    }
  }

  const bool pathChanged = (m_currentPath != normalized);
  m_currentPath = normalized;
  if (pathChanged) {
    emit currentPathChanged();
  }
  emit historyChanged();
  return true;
}

bool NavigationSession::navigateTo(const QString &path) {
  const QString normalized = normalizeLocalPath(path);
  return setCurrentPathInternal(normalized, true, false);
}

bool NavigationSession::resetTo(const QString &path) {
  const QString normalized = normalizeLocalPath(path);
  return setCurrentPathInternal(normalized, false, true);
}

void NavigationSession::goBack() {
  if (!canGoBack()) {
    return;
  }
  --m_currentIndex;
  const QString path = m_entries.at(m_currentIndex);
  QString error;
  if (!isAccessibleDirectory(path, &error)) {
    setLastError(error);
    // 仍更新展示路径，与「停留在历史项但提示失败」一致
  } else {
    clearError();
  }
  if (m_currentPath != path) {
    m_currentPath = path;
    emit currentPathChanged();
  }
  emit historyChanged();
}

void NavigationSession::goForward() {
  if (!canGoForward()) {
    return;
  }
  ++m_currentIndex;
  const QString path = m_entries.at(m_currentIndex);
  QString error;
  if (!isAccessibleDirectory(path, &error)) {
    setLastError(error);
  } else {
    clearError();
  }
  if (m_currentPath != path) {
    m_currentPath = path;
    emit currentPathChanged();
  }
  emit historyChanged();
}

void NavigationSession::reload() {
  if (m_currentPath.isEmpty()) {
    setLastError(QStringLiteral("当前无有效目录"));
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

bool NavigationSession::submitAddress(const QString &raw) {
  const ParseResult parsed = parseAddressInput(raw);
  switch (parsed.kind) {
  case ParseKind::NoOp:
    clearError();
    return true;
  case ParseKind::Reject:
    setLastError(parsed.message);
    return false;
  case ParseKind::Navigate:
    return navigateTo(parsed.path);
  }
  return false;
}
