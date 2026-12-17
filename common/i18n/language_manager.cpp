#include "language_manager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QSettings>

static void initI18nResources() { Q_INIT_RESOURCE(mti18n_translations); }

namespace {
constexpr auto kOrgName = "huable";
constexpr auto kAppName = "Proxima";
constexpr auto kLanguageKey = "language";
} // namespace

LanguageManager::LanguageManager(QObject *parent) : QObject(parent) {
  initI18nResources();
  m_languageMode = readStoredMode();
  m_effectiveLanguage = resolveEffectiveLanguage(m_languageMode);

  m_reloadTimer.setSingleShot(true);
  m_reloadTimer.setInterval(80);
  connect(&m_reloadTimer, &QTimer::timeout, this,
          &LanguageManager::reloadFromSettings);
  connect(&m_watcher, &QFileSystemWatcher::fileChanged, this,
          [this]() { m_reloadTimer.start(); });
  connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this,
          [this]() { m_reloadTimer.start(); });

  m_pollTimer.setInterval(800);
  connect(&m_pollTimer, &QTimer::timeout, this, [this]() {
    const QFileInfo fi(settingsFilePath());
    const qint64 mtime = fi.exists() ? fi.lastModified().toMSecsSinceEpoch() : 0;
    if (mtime != m_lastMtimeMs) {
      m_lastMtimeMs = mtime;
      reloadFromSettings();
    }
  });
}

QString LanguageManager::languageMode() const { return m_languageMode; }

QString LanguageManager::effectiveLanguage() const {
  return m_effectiveLanguage;
}

QString LanguageManager::normalizeMode(const QString &raw) {
  const QString trimmed = raw.trimmed();
  if (trimmed == QStringLiteral("zh_CN") ||
      trimmed == QStringLiteral("en_US") ||
      trimmed == QStringLiteral("system")) {
    return trimmed;
  }
  return QStringLiteral("system");
}

QString LanguageManager::resolveEffectiveLanguage(const QString &mode) {
  if (mode == QStringLiteral("zh_CN")) {
    return QStringLiteral("zh_CN");
  }
  if (mode == QStringLiteral("en_US")) {
    return QStringLiteral("en_US");
  }
  const QLocale sysLocale = QLocale::system();
  if (sysLocale.language() == QLocale::Chinese) {
    return QStringLiteral("zh_CN");
  }
  const QStringList uiLangs = sysLocale.uiLanguages();
  if (!uiLangs.isEmpty() &&
      uiLangs.first().startsWith(QStringLiteral("zh"), Qt::CaseInsensitive)) {
    return QStringLiteral("zh_CN");
  }
  return QStringLiteral("en_US");
}

QString LanguageManager::settingsFilePath() const {
  const QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                           QString::fromLatin1(kOrgName),
                           QString::fromLatin1(kAppName));
  return settings.fileName();
}

QString LanguageManager::readStoredMode() const {
  QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                     QString::fromLatin1(kOrgName),
                     QString::fromLatin1(kAppName));
  if (settings.status() != QSettings::NoError) {
    return QStringLiteral("system");
  }
  return normalizeMode(
    settings.value(QString::fromLatin1(kLanguageKey), QStringLiteral("system"))
      .toString());
}

void LanguageManager::writeStoredMode(const QString &mode) const {
  QSettings settings(QSettings::IniFormat, QSettings::UserScope,
                     QString::fromLatin1(kOrgName),
                     QString::fromLatin1(kAppName));
  const QFileInfo fi(settings.fileName());
  QDir().mkpath(fi.absolutePath());
  settings.setValue(QString::fromLatin1(kLanguageKey), mode);
  settings.sync();
}

void LanguageManager::setLanguageMode(const QString &mode) {
  const QString normalized = normalizeMode(mode);
  const QString nextEffective = resolveEffectiveLanguage(normalized);
  const bool changed =
    (m_languageMode != normalized) || (m_effectiveLanguage != nextEffective);

  m_languageMode = normalized;
  m_effectiveLanguage = nextEffective;
  writeStoredMode(normalized);
  applyLanguage();

  if (changed) {
    emit languageChanged();
  }
}

void LanguageManager::attachEngine(QQmlEngine *engine) {
  if (!engine) {
    return;
  }
  for (const auto &existing : std::as_const(m_engines)) {
    if (existing.data() == engine) {
      return;
    }
  }
  m_engines.append(engine);
  if (m_effectiveLanguage == QStringLiteral("en_US")) {
    engine->retranslate();
  }
}

void LanguageManager::applyLanguage() {
  QCoreApplication *app = QCoreApplication::instance();
  const QString target = m_effectiveLanguage;

  if (m_loadedLanguage != target) {
    if (m_translatorInstalled && app) {
      app->removeTranslator(&m_translator);
      m_translatorInstalled = false;
    }

    if (target == QStringLiteral("en_US")) {
      if (m_translator.load(QStringLiteral(":/i18n/proxima_en_US.qm")) && app) {
        app->installTranslator(&m_translator);
        m_translatorInstalled = true;
      }
    }
    m_loadedLanguage = target;
  }

  for (int i = m_engines.size() - 1; i >= 0; --i) {
    if (!m_engines[i]) {
      m_engines.removeAt(i);
      continue;
    }
    m_engines[i]->retranslate();
  }
}

void LanguageManager::startWatching() {
  m_watching = true;
  const QFileInfo fi(settingsFilePath());
  m_lastMtimeMs = fi.exists() ? fi.lastModified().toMSecsSinceEpoch() : 0;
  refreshWatchPaths();
  if (!m_pollTimer.isActive()) {
    m_pollTimer.start();
  }
}

void LanguageManager::refreshWatchPaths() {
  if (!m_watching) {
    return;
  }
  const QString filePath = settingsFilePath();
  const QFileInfo fi(filePath);
  const QString dirPath = fi.absolutePath();
  QDir().mkpath(dirPath);

  if (!m_watcher.directories().contains(dirPath)) {
    m_watcher.addPath(dirPath);
  }
  if (fi.exists() && !m_watcher.files().contains(filePath)) {
    m_watcher.addPath(filePath);
  }
}

void LanguageManager::reloadFromSettings() {
  refreshWatchPaths();

  const QString nextMode = readStoredMode();
  const QString nextEffective = resolveEffectiveLanguage(nextMode);
  const bool changed =
    (m_languageMode != nextMode) || (m_effectiveLanguage != nextEffective);
  if (!changed) {
    return;
  }

  m_languageMode = nextMode;
  m_effectiveLanguage = nextEffective;
  applyLanguage();
  emit languageChanged();
}
