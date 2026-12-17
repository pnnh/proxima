#include "pdf_launcher.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStringList>

PdfLauncher::PdfLauncher(QString fallbackExecutable, QObject *parent)
    : QObject(parent), m_fallbackExecutable(std::move(fallbackExecutable)) {}

QString PdfLauncher::lastError() const { return m_lastError; }

void PdfLauncher::setLastError(const QString &message) {
  if (m_lastError == message) {
    return;
  }
  m_lastError = message;
  emit lastErrorChanged();
}

QString PdfLauncher::resolveExecutable() const {
  const QString appDir = QCoreApplication::applicationDirPath();
  QStringList candidates;

#ifdef Q_OS_WIN
  candidates << QDir(appDir).filePath(QStringLiteral("MTPdf.exe"));
#elif defined(Q_OS_MACOS)
  candidates << QDir(appDir).filePath(QStringLiteral("MTPdf"))
             << QDir(appDir).filePath(
                  QStringLiteral("MTPdf.app/Contents/MacOS/MTPdf"))
             << QDir(appDir).filePath(
                  QStringLiteral("../../../MTPdf.app/Contents/MacOS/MTPdf"));
#else
  candidates << QDir(appDir).filePath(QStringLiteral("MTPdf"));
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

bool PdfLauncher::openFile(const QString &filePath) {
  setLastError({});

  if (filePath.trimmed().isEmpty()) {
    setLastError(QStringLiteral("当前没有可打开的 PDF 文件"));
    return false;
  }

  const QFileInfo fileInfo(filePath);
  if (!fileInfo.exists() || !fileInfo.isFile()) {
    setLastError(QStringLiteral("找不到指定的 PDF 文件"));
    return false;
  }
  if (!fileInfo.isReadable()) {
    setLastError(QStringLiteral("没有权限读取该 PDF 文件"));
    return false;
  }

  const QString executable = resolveExecutable();
  if (executable.isEmpty()) {
    setLastError(QStringLiteral("未找到独立 PDF 阅读器程序（MTPdf）"));
    return false;
  }

  const bool started =
    QProcess::startDetached(executable, {fileInfo.absoluteFilePath()});
  if (!started) {
    setLastError(QStringLiteral("无法启动独立 PDF 阅读器窗口"));
    return false;
  }
  return true;
}
