#pragma once

#include <QString>
#include <QStringList>
#include <QObject>
#include <QtQml/qqmlregistration.h>

/**
 * 单标签文件壳本地导航会话：当前路径 + 双向历史。
 * 路径解析遵循 specs/009 contracts/local-path-navigation-contract.md
 */
class NavigationSession : public QObject {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentPathChanged)
  Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY historyChanged)
  Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY historyChanged)
  Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
  explicit NavigationSession(QObject *parent = nullptr);

  [[nodiscard]] QString currentPath() const;
  [[nodiscard]] bool canGoBack() const;
  [[nodiscard]] bool canGoForward() const;
  [[nodiscard]] QString lastError() const;

  /** 新导航：截断前进分支并追加路径（调用前应由调用方保证路径有效，或走 submitAddress） */
  Q_INVOKABLE bool navigateTo(const QString &path);
  /** 侧栏切换根：历史重置为仅含该路径 */
  Q_INVOKABLE bool resetTo(const QString &path);
  Q_INVOKABLE void goBack();
  Q_INVOKABLE void goForward();
  /** 触发列表重载信号；不改变 currentPath */
  Q_INVOKABLE void reload();
  /** 地址栏提交：解析 + 校验 + 成功则 navigateTo */
  Q_INVOKABLE bool submitAddress(const QString &raw);
  Q_INVOKABLE void clearError();
  Q_INVOKABLE void reportError(const QString &message);

signals:
  void currentPathChanged();
  void historyChanged();
  void lastErrorChanged();
  void reloadRequested();

private:
  enum class ParseKind { Navigate, Reject, NoOp };

  struct ParseResult {
    ParseKind kind{ParseKind::NoOp};
    QString path;
    QString message;
  };

  [[nodiscard]] ParseResult parseAddressInput(const QString &raw) const;
  [[nodiscard]] static QString normalizeLocalPath(const QString &input);
  [[nodiscard]] static bool isAccessibleDirectory(const QString &path, QString *errorOut);
  bool setCurrentPathInternal(const QString &path, bool recordHistory, bool resetHistory);
  void setLastError(const QString &message);

  QString m_currentPath;
  QStringList m_entries;
  int m_currentIndex{-1};
  QString m_lastError;
};
