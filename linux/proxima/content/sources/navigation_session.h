#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

/**
 * 单标签导航会话：本地文件 + 可选 http(s) 网页，统一历史。
 * 契约：009 local-path + 011 web-navigation
 */
class NavigationSession : public QObject {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentPathChanged)
  Q_PROPERTY(QString contentKind READ contentKind NOTIFY contentKindChanged)
  Q_PROPERTY(bool webBrowsingEnabled READ webBrowsingEnabled WRITE
               setWebBrowsingEnabled NOTIFY webBrowsingEnabledChanged)
  Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY historyChanged)
  Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY historyChanged)
  Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
  explicit NavigationSession(QObject *parent = nullptr);

  [[nodiscard]] QString currentPath() const;
  [[nodiscard]] QString contentKind() const;
  [[nodiscard]] bool webBrowsingEnabled() const;
  void setWebBrowsingEnabled(bool enabled);
  [[nodiscard]] bool canGoBack() const;
  [[nodiscard]] bool canGoForward() const;
  [[nodiscard]] QString lastError() const;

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
  void webBrowsingEnabledChanged();
  void historyChanged();
  void lastErrorChanged();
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
  [[nodiscard]] static bool isHttpUrl(const QString &trimmed);
  bool applyEntry(const HistoryEntry &entry, bool recordHistory,
                  bool resetHistory);
  void setLastError(const QString &message);

  QString m_currentPath;
  QString m_contentKind{QStringLiteral("file")};
  bool m_webBrowsingEnabled{false};
  QList<HistoryEntry> m_entries;
  int m_currentIndex{-1};
  QString m_lastError;
  bool m_suppressWebNote{false};
};
