#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

/** 本地文件命令：新建/重命名/废纸篓（情境命令条 017+） */
class FileOps : public QObject {
  Q_OBJECT
  QML_ELEMENT

public:
  explicit FileOps(QObject *parent = nullptr);

  Q_INVOKABLE QString createFolder(const QString &parentDir, const QString &name);
  Q_INVOKABLE QString createTextFile(const QString &parentDir, const QString &name);
  Q_INVOKABLE bool renamePath(const QString &path, const QString &newName, QString *errorOut = nullptr);
  Q_INVOKABLE QString renamePathQml(const QString &path, const QString &newName);
  Q_INVOKABLE bool moveToTrash(const QString &path, QString *errorOut = nullptr);
  Q_INVOKABLE QString moveToTrashQml(const QString &path);
  Q_INVOKABLE bool existsInDir(const QString &parentDir, const QString &name) const;
};
