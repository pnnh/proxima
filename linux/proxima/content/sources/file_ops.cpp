#include "file_ops.h"
#include <QCoreApplication>

#include <QDir>
#include <QFile>
#include <QFileInfo>

FileOps::FileOps(QObject *parent) : QObject(parent) {}

bool FileOps::existsInDir(const QString &parentDir, const QString &name) const {
  return QFileInfo(QDir(parentDir).filePath(name)).exists();
}

QString FileOps::createFolder(const QString &parentDir, const QString &name) {
  const QString trimmed = name.trimmed();
  if (parentDir.isEmpty() || trimmed.isEmpty()) {
    return {};
  }
  if (existsInDir(parentDir, trimmed)) {
    return {};
  }
  QDir dir(parentDir);
  if (!dir.mkdir(trimmed)) {
    return {};
  }
  return dir.filePath(trimmed);
}

QString FileOps::createTextFile(const QString &parentDir, const QString &name) {
  QString trimmed = name.trimmed();
  if (parentDir.isEmpty() || trimmed.isEmpty()) {
    return {};
  }
  if (!trimmed.contains(QLatin1Char('.'))) {
    trimmed += QStringLiteral(".txt");
  }
  if (existsInDir(parentDir, trimmed)) {
    return {};
  }
  const QString path = QDir(parentDir).filePath(trimmed);
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    return {};
  }
  file.close();
  return path;
}

bool FileOps::renamePath(const QString &path, const QString &newName, QString *errorOut) {
  const QString trimmed = newName.trimmed();
  if (path.isEmpty() || trimmed.isEmpty()) {
    if (errorOut) *errorOut = QCoreApplication::translate("FileOps", "名称无效");
    return false;
  }
  if (trimmed.contains(QChar('/')) || trimmed.contains(QChar(0x5c))) {
    if (errorOut) *errorOut = QCoreApplication::translate("FileOps", "名称不能包含路径分隔符");
    return false;
  }
  const QFileInfo info(path);
  if (!info.exists()) {
    if (errorOut) *errorOut = QCoreApplication::translate("FileOps", "目标不存在");
    return false;
  }
  const QString dest = info.dir().filePath(trimmed);
  if (QFileInfo::exists(dest)) {
    if (errorOut) *errorOut = QCoreApplication::translate("FileOps", "同名项目已存在");
    return false;
  }
  if (!QFile::rename(path, dest)) {
    if (errorOut) *errorOut = QCoreApplication::translate("FileOps", "重命名失败");
    return false;
  }
  return true;
}

QString FileOps::renamePathQml(const QString &path, const QString &newName) {
  QString err;
  const QFileInfo info(path);
  const QString dest = info.dir().filePath(newName.trimmed());
  if (renamePath(path, newName, &err)) {
    return dest;
  }
  return QStringLiteral("ERROR:") + err;
}

bool FileOps::moveToTrash(const QString &path, QString *errorOut) {
  if (path.isEmpty() || !QFileInfo::exists(path)) {
    if (errorOut) *errorOut = QCoreApplication::translate("FileOps", "目标不存在");
    return false;
  }
  if (!QFile::moveToTrash(path)) {
    if (errorOut) *errorOut = QCoreApplication::translate("FileOps", "无法移入废纸篓");
    return false;
  }
  return true;
}

QString FileOps::moveToTrashQml(const QString &path) {
  QString err;
  if (moveToTrash(path, &err)) {
    return QStringLiteral("OK");
  }
  return QStringLiteral("ERROR:") + err;
}
