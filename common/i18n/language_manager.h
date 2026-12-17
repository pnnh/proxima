#pragma once

#include <QFileSystemWatcher>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
#include <QTimer>
#include <QTranslator>

/**
 * 跨应用共享语言管理器：读写共享 INI 语言配置，按系统语言回退，
 * 安装/卸载 QTranslator 并驱动 QML 引擎实时重译（retranslate）。
 */
class LanguageManager : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString languageMode READ languageMode WRITE setLanguageMode
               NOTIFY languageChanged)
  Q_PROPERTY(QString effectiveLanguage READ effectiveLanguage NOTIFY
               languageChanged)

public:
  explicit LanguageManager(QObject *parent = nullptr);

  [[nodiscard]] QString languageMode() const;
  [[nodiscard]] QString effectiveLanguage() const;

  Q_INVOKABLE void setLanguageMode(const QString &mode);
  Q_INVOKABLE QString settingsFilePath() const;

  void attachEngine(QQmlEngine *engine);
  void applyLanguage();
  void startWatching();

signals:
  void languageChanged();

private slots:
  void reloadFromSettings();

private:
  [[nodiscard]] static QString normalizeMode(const QString &raw);
  [[nodiscard]] static QString resolveEffectiveLanguage(const QString &mode);
  [[nodiscard]] QString readStoredMode() const;
  void writeStoredMode(const QString &mode) const;
  void refreshWatchPaths();

  QString m_languageMode{QStringLiteral("system")};
  QString m_effectiveLanguage{QStringLiteral("en_US")};
  QString m_loadedLanguage;
  QTranslator m_translator;
  bool m_translatorInstalled{false};
  QList<QPointer<QQmlEngine>> m_engines;
  QFileSystemWatcher m_watcher;
  QTimer m_reloadTimer;
  QTimer m_pollTimer;
  qint64 m_lastMtimeMs{0};
  bool m_watching{false};
};
