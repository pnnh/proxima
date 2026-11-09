#pragma once

#include <qabstractitemmodel.h>
#include <QtQml/qqmlregistration.h>

typedef QVector<QString> FileViewData;

class FileViewModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(bool directories READ directories WRITE setDirectories)
  Q_PROPERTY(bool files READ files WRITE setFiles)
  Q_PROPERTY(QString parentPath READ parentPath WRITE setParentPath)
  Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
  explicit FileViewModel(QObject *parent = nullptr);
  ~FileViewModel() override;

  FileViewModel(const FileViewModel &) = delete;
  FileViewModel &operator=(const FileViewModel &) = delete;
  FileViewModel(FileViewModel &&) = delete;
  FileViewModel &operator=(FileViewModel &&) = delete;

  [[nodiscard]] bool directories() const;
  void setDirectories(const bool &directories);
  [[nodiscard]] bool files() const;
  void setFiles(const bool &files);
  [[nodiscard]] QString parentPath() const;
  void setParentPath(const QString &parentPath);
  [[nodiscard]] QString lastError() const;
  Q_INVOKABLE void reload();
  Q_INVOKABLE void clearError();

  [[nodiscard]] int rowCount(const QModelIndex &parent) const override;
  [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
  [[nodiscard]] QVariant
  data(const QModelIndex &index, int role) const override;

signals:
  void lastErrorChanged();

private:
  bool m_directories{true};
  bool m_files{true};
  QString m_parentPath{""};
  QString m_lastError;
  void loadData();
  void setLastError(const QString &message);
  QHash<int, QByteArray> dataNames;
  QVector<FileViewData> dataList;
};
