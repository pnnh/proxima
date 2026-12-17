#include "navigation_session.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QUrl>

#include <quark/services/filesystem/filesystem.h>

namespace {
constexpr qint64 kMaxTextPreviewBytes = 512 * 1024;

const QSet<QString> &imageExtensions() {
  static const QSet<QString> kExts = {
    QStringLiteral("png"),  QStringLiteral("jpg"), QStringLiteral("jpeg"),
    QStringLiteral("gif"),  QStringLiteral("webp"), QStringLiteral("bmp")};
  return kExts;
}

const QSet<QString> &textExtensions() {
  static const QSet<QString> kExts = {
    QStringLiteral("txt"),  QStringLiteral("md"),   QStringLiteral("json"),
    QStringLiteral("xml"),  QStringLiteral("csv"),  QStringLiteral("log"),
    QStringLiteral("cmake"), QStringLiteral("toml"), QStringLiteral("yml"),
    QStringLiteral("yaml"), QStringLiteral("ini"),  QStringLiteral("html"),
    QStringLiteral("htm"),  QStringLiteral("css"),  QStringLiteral("js"),
    QStringLiteral("ts"),   QStringLiteral("py"),   QStringLiteral("cpp"),
    QStringLiteral("h"),    QStringLiteral("hpp"),  QStringLiteral("c"),
    QStringLiteral("cc"),   QStringLiteral("rs"),   QStringLiteral("go"),
    QStringLiteral("java"), QStringLiteral("sh"),   QStringLiteral("bat"),
    QStringLiteral("ps1"),  QStringLiteral("qml")};
  return kExts;
}
} // namespace

NavigationSession::NavigationSession(QObject *parent) : QObject(parent) {
  const auto home = QString::fromStdString(quark::UserHomeDirectory());
  if (!home.isEmpty()) {
    resetTo(home);
  }
}

QString NavigationSession::currentPath() const { return m_currentPath; }

QString NavigationSession::contentKind() const { return m_contentKind; }

QString NavigationSession::localMode() const { return m_localMode; }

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

QString NavigationSession::previewText() const { return m_previewText; }

bool NavigationSession::previewTruncated() const { return m_previewTruncated; }

QUrl NavigationSession::imageUrl() const { return m_imageUrl; }

QUrl NavigationSession::pdfUrl() const { return m_pdfUrl; }

QString NavigationSession::fileInfoName() const { return m_fileInfoName; }

QString NavigationSession::fileInfoSizeText() const {
  return m_fileInfoSizeText;
}

QString NavigationSession::fileInfoModified() const {
  return m_fileInfoModified;
}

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

QString NavigationSession::extensionLower(const QString &path) {
  const QFileInfo info(path);
  return info.suffix().toLower();
}

QString NavigationSession::formatFileSize(qint64 bytes) {
  if (bytes < 1024) {
    return QStringLiteral("%1 B").arg(bytes);
  }
  if (bytes < 1024 * 1024) {
    return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
  }
  if (bytes < 1024LL * 1024 * 1024) {
    return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
  }
  return QStringLiteral("%1 GB").arg(bytes / (1024.0 * 1024.0 * 1024.0), 0, 'f',
                                     2);
}

QString NavigationSession::classifyLocalMode(const QString &path) {
  const QFileInfo info(path);
  if (info.isDir()) {
    return QStringLiteral("directory");
  }
  const auto ext = extensionLower(path);
  if (imageExtensions().contains(ext)) {
    return QStringLiteral("imagePreview");
  }
  if (textExtensions().contains(ext)) {
    return QStringLiteral("textPreview");
  }
  if (ext == QStringLiteral("pdf")) {
    return QStringLiteral("pdfPreview");
  }
  return QStringLiteral("fileInfo");
}

QString NavigationSession::normalizeLocalPath(const QString &input) {
  QString candidate = input.trimmed();
  if (candidate.isEmpty()) {
    return candidate;
  }

  // Windows 盘符路径：C:\... 或 C:/...
  static const QRegularExpression driveRe(
    QStringLiteral(R"(^[A-Za-z]:[/\\])"));
  if (driveRe.match(candidate).hasMatch()) {
    candidate = QDir::fromNativeSeparators(candidate);
    return QDir::cleanPath(candidate);
  }

  const QUrl url(candidate);
  if (url.isLocalFile()) {
    candidate = url.toLocalFile();
  } else if (candidate.startsWith(QStringLiteral("file:"),
                                   Qt::CaseInsensitive)) {
    candidate = QUrl::fromUserInput(candidate).toLocalFile();
    if (candidate.isEmpty()) {
      // 回退：quark ResolvePath（已修复剥离 file://）
      candidate = QString::fromStdString(
        quark::ResolvePath(input.trimmed().toStdString()));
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

bool NavigationSession::isAccessibleFile(const QString &path,
                                         QString *errorOut) {
  const QFileInfo info(path);
  if (!info.exists()) {
    if (errorOut) {
      *errorOut = QStringLiteral("文件不存在");
    }
    return false;
  }
  if (!info.isFile()) {
    if (errorOut) {
      *errorOut = QStringLiteral("不是有效文件");
    }
    return false;
  }
  if (!info.isReadable()) {
    if (errorOut) {
      *errorOut = QStringLiteral("无法读取该文件");
    }
    return false;
  }
  return true;
}

bool NavigationSession::isAccessibleLocalTarget(const QString &path,
                                                QString *errorOut) {
  const QFileInfo info(path);
  if (!info.exists()) {
    if (errorOut) {
      *errorOut = QStringLiteral("路径不存在");
    }
    return false;
  }
  if (info.isDir()) {
    return isAccessibleDirectory(path, errorOut);
  }
  return isAccessibleFile(path, errorOut);
}

void NavigationSession::clearPreviewPayload() {
  m_previewText.clear();
  m_previewTruncated = false;
  m_imageUrl = QUrl();
  m_pdfUrl = QUrl();
  m_fileInfoName.clear();
  m_fileInfoSizeText.clear();
  m_fileInfoModified.clear();
}

void NavigationSession::loadPreviewPayload(const QString &path,
                                           const QString &mode) {
  clearPreviewPayload();
  const QFileInfo info(path);

  if (mode == QStringLiteral("textPreview")) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
      setLastError(QStringLiteral("无法读取文本文件"));
      return;
    }
    const QByteArray data = file.read(kMaxTextPreviewBytes + 1);
    m_previewTruncated = data.size() > kMaxTextPreviewBytes;
    const QByteArray slice =
      m_previewTruncated ? data.left(kMaxTextPreviewBytes) : data;
    m_previewText = QString::fromUtf8(slice);
    if (m_previewText.contains(QChar::ReplacementCharacter)) {
      m_previewText = QString::fromLatin1(slice);
    }
    return;
  }

  if (mode == QStringLiteral("imagePreview")) {
    m_imageUrl = QUrl::fromLocalFile(info.absoluteFilePath());
    return;
  }

  if (mode == QStringLiteral("pdfPreview")) {
    m_pdfUrl = QUrl::fromLocalFile(info.absoluteFilePath());
    return;
  }

  if (mode == QStringLiteral("fileInfo")) {
    m_fileInfoName = info.fileName();
    m_fileInfoSizeText = formatFileSize(info.size());
    m_fileInfoModified =
      info.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
  }
}

void NavigationSession::updateLocalPresentation(const QString &path) {
  const QString mode = classifyLocalMode(path);
  const bool modeChanged = (m_localMode != mode);
  m_localMode = mode;
  if (mode == QStringLiteral("directory")) {
    clearPreviewPayload();
  } else {
    loadPreviewPayload(path, mode);
  }
  if (modeChanged) {
    emit localModeChanged();
  }
  emit previewPayloadChanged();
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
  if (lower.contains(QStringLiteral("://")) &&
      !lower.startsWith(QStringLiteral("file:"))) {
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
  if (!isAccessibleLocalTarget(candidate, &error)) {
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
    if (!isAccessibleLocalTarget(entry.uri, &error)) {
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

  if (entry.kind == QStringLiteral("file")) {
    updateLocalPresentation(entry.uri);
  } else {
    if (m_localMode != QStringLiteral("directory")) {
      m_localMode = QStringLiteral("directory");
      emit localModeChanged();
    }
    clearPreviewPayload();
    emit previewPayloadChanged();
  }

  if (kindChanged) {
    emit contentKindChanged();
  }
  if (pathChanged) {
    emit currentPathChanged();
  }
  emit historyChanged();
  return true;
}

bool NavigationSession::applyLocalTarget(const QString &path, bool recordHistory,
                                         bool resetHistory) {
  HistoryEntry entry{QStringLiteral("file"), path};
  return applyEntry(entry, recordHistory, resetHistory);
}

void NavigationSession::presentHistoryEntry(const HistoryEntry &entry) {
  const bool pathChanged = (m_currentPath != entry.uri);
  const bool kindChanged = (m_contentKind != entry.kind);
  m_suppressWebNote = true;
  m_currentPath = entry.uri;
  m_contentKind = entry.kind;
  m_suppressWebNote = false;

  if (entry.kind == QStringLiteral("file")) {
    QString error;
    if (!isAccessibleLocalTarget(entry.uri, &error)) {
      setLastError(error);
    } else {
      clearError();
      updateLocalPresentation(entry.uri);
    }
  } else {
    clearError();
    if (m_localMode != QStringLiteral("directory")) {
      m_localMode = QStringLiteral("directory");
      emit localModeChanged();
    }
    clearPreviewPayload();
    emit previewPayloadChanged();
  }

  if (kindChanged) {
    emit contentKindChanged();
  }
  if (pathChanged) {
    emit currentPathChanged();
  }
  emit historyChanged();
}

bool NavigationSession::navigateTo(const QString &path) {
  const QString normalized = normalizeLocalPath(path);
  QString error;
  if (!isAccessibleLocalTarget(normalized, &error)) {
    setLastError(error);
    return false;
  }
  return applyLocalTarget(normalized, true, false);
}

bool NavigationSession::navigateWeb(const QString &url) {
  HistoryEntry entry{QStringLiteral("web"), url.trimmed()};
  return applyEntry(entry, true, false);
}

bool NavigationSession::resetTo(const QString &path) {
  const QString normalized = normalizeLocalPath(path);
  QString error;
  if (!isAccessibleLocalTarget(normalized, &error)) {
    setLastError(error);
    return false;
  }
  return applyLocalTarget(normalized, false, true);
}

void NavigationSession::goBack() {
  if (!canGoBack()) {
    return;
  }
  --m_currentIndex;
  presentHistoryEntry(m_entries.at(m_currentIndex));
}

void NavigationSession::goForward() {
  if (!canGoForward()) {
    return;
  }
  ++m_currentIndex;
  presentHistoryEntry(m_entries.at(m_currentIndex));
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
  if (!isAccessibleLocalTarget(m_currentPath, &error)) {
    setLastError(error);
    return;
  }
  clearError();
  updateLocalPresentation(m_currentPath);
  if (m_localMode == QStringLiteral("directory")) {
    emit reloadRequested();
  }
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
