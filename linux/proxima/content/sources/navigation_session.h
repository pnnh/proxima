#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>
#include <QtQml/qqmlregistration.h>

/**
 * 单标签导航会话：本地目录/文件预览 + 可选 http(s) 网页，统一历史。
 * 契约：009 local-path + 011 web-navigation + 012 local-target-preview
 */
class NavigationSession : public QObject {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentPathChanged)
  Q_PROPERTY(QString contentKind READ contentKind NOTIFY contentKindChanged)
  Q_PROPERTY(QString localMode READ localMode NOTIFY localModeChanged)
  Q_PROPERTY(bool webBrowsingEnabled READ webBrowsingEnabled WRITE
               setWebBrowsingEnabled NOTIFY webBrowsingEnabledChanged)
  Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY historyChanged)
  Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY historyChanged)
  Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
  Q_PROPERTY(QString previewText READ previewText NOTIFY previewPayloadChanged)
  Q_PROPERTY(bool previewTruncated READ previewTruncated NOTIFY
               previewPayloadChanged)
  Q_PROPERTY(QUrl imageUrl READ imageUrl NOTIFY previewPayloadChanged)
  Q_PROPERTY(QUrl pdfUrl READ pdfUrl NOTIFY previewPayloadChanged)
  Q_PROPERTY(
    QString fileInfoName READ fileInfoName NOTIFY previewPayloadChanged)
  Q_PROPERTY(QString fileInfoSizeText READ fileInfoSizeText NOTIFY
               previewPayloadChanged)
  Q_PROPERTY(QString fileInfoModified READ fileInfoModified NOTIFY
               previewPayloadChanged)

public:
  explicit NavigationSession(QObject *parent = nullptr);

  [[nodiscard]] QString currentPath() const;
  [[nodiscard]] QString contentKind() const;
  [[nodiscard]] QString localMode() const;
  [[nodiscard]] bool webBrowsingEnabled() const;
  void setWebBrowsingEnabled(bool enabled);
  [[nodiscard]] bool canGoBack() const;
  [[nodiscard]] bool canGoForward() const;
  [[nodiscard]] QString lastError() const;
  [[nodiscard]] QString previewText() const;
  [[nodiscard]] bool previewTruncated() const;
  [[nodiscard]] QUrl imageUrl() const;
  [[nodiscard]] QUrl pdfUrl() const;
  [[nodiscard]] QString fileInfoName() const;
  [[nodiscard]] QString fileInfoSizeText() const;
  [[nodiscard]] QString fileInfoModified() const;

  Q_INVOKABLE bool navigateTo(const QString &path);
  Q_INVOKABLE bool navigateWeb(const QString &url);
  Q_INVOKABLE bool resetTo(const QString &path);
  Q_INVOKABLE void goBack();
  Q_INVOKABLE void goForward();
  Q_INVOKABLE void reload();
  Q_INVOKABLE bool submitAddress(const QString &raw);
  /** 网页内导航导致 URL 变化时由 WebPane 调用 */
  Q_INVOKABLE void noteWebUrl(const QString &url);
  Q_INVOKABLE void clearError();
  Q_INVOKABLE void reportError(const QString &message);

signals:
  void currentPathChanged();
  void contentKindChanged();
  void localModeChanged();
  void webBrowsingEnabledChanged();
  void historyChanged();
  void lastErrorChanged();
  void previewPayloadChanged();
  void reloadRequested();
  void webReloadRequested();

private:
  enum class ParseKind { NavigateFile, NavigateWeb, Reject, NoOp };

  struct ParseResult {
    ParseKind kind{ParseKind::NoOp};
    QString uri;
    QString message;
  };

  struct HistoryEntry {
    QString kind; // "file" | "web"
    QString uri;
  };

  [[nodiscard]] ParseResult parseAddressInput(const QString &raw) const;
  [[nodiscard]] static QString normalizeLocalPath(const QString &input);
  [[nodiscard]] static bool isAccessibleDirectory(const QString &path,
                                                    QString *errorOut);
  [[nodiscard]] static bool isAccessibleFile(const QString &path,
                                             QString *errorOut);
  [[nodiscard]] static bool isAccessibleLocalTarget(const QString &path,
                                                    QString *errorOut);
  [[nodiscard]] static bool isHttpUrl(const QString &trimmed);
  [[nodiscard]] static QString classifyLocalMode(const QString &path);
  [[nodiscard]] static QString extensionLower(const QString &path);
  [[nodiscard]] static QString formatFileSize(qint64 bytes);
  bool applyEntry(const HistoryEntry &entry, bool recordHistory,
                  bool resetHistory);
  bool applyLocalTarget(const QString &path, bool recordHistory,
                        bool resetHistory);
  void presentHistoryEntry(const HistoryEntry &entry);
  void updateLocalPresentation(const QString &path);
  void clearPreviewPayload();
  void loadPreviewPayload(const QString &path, const QString &mode);
  void setLastError(const QString &message);

  QString m_currentPath;
  QString m_contentKind{QStringLiteral("file")};
  QString m_localMode{QStringLiteral("directory")};
  bool m_webBrowsingEnabled{false};
  QList<HistoryEntry> m_entries;
  int m_currentIndex{-1};
  QString m_lastError;
  bool m_suppressWebNote{false};

  QString m_previewText;
  bool m_previewTruncated{false};
  QUrl m_imageUrl;
  QUrl m_pdfUrl;
  QString m_fileInfoName;
  QString m_fileInfoSizeText;
  QString m_fileInfoModified;
};
