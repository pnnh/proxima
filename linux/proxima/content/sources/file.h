#pragma once

#include <QtQml/qqmlregistration.h>
#include <qabstractitemmodel.h>

#include <QDateTime>
#include <QString>
#include <QVector>
#include <memory>
#include <vector>

class FileViewModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(bool directories READ directories WRITE setDirectories)
  Q_PROPERTY(bool files READ files WRITE setFiles)
  Q_PROPERTY(QString parentPath READ parentPath WRITE setParentPath)
  Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
  enum Roles {
    UidRole = Qt::UserRole,
    NameRole,
    PathRole,
    IsDirRole,
    DepthRole,
    ExpandedRole,
    TypeTextRole,
    ModifiedTextRole,
    SizeTextRole,
  };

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
  Q_INVOKABLE void toggleExpanded(int row);

  [[nodiscard]] int rowCount(const QModelIndex &parent) const override;
  [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
  [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;

signals:
  void lastErrorChanged();

private:
  struct FileEntry {
    QString uid;
    QString name;
    QString path;
    bool isDir{false};
    qint64 sizeBytes{-1};
    QDateTime modified;
    int depth{0};
    bool expanded{false};
    bool childrenLoaded{false};
    FileEntry *parent{nullptr};
    std::vector<std::unique_ptr<FileEntry>> children;
  };

  bool m_directories{true};
  bool m_files{true};
  QString m_parentPath;
  QString m_lastError;
  std::vector<std::unique_ptr<FileEntry>> m_roots;
  QVector<FileEntry *> m_visible;

  void loadData();
  void setLastError(const QString &message);
  void rebuildVisible();
  void appendVisibleRecursive(FileEntry *entry);
  bool loadChildren(FileEntry *entry);
  [[nodiscard]] static std::unique_ptr<FileEntry>
  makeEntry(const QString &uid, const QString &name, const QString &path,
            bool isDir, int depth, FileEntry *parent);
  [[nodiscard]] static QString formatSize(qint64 bytes);
  [[nodiscard]] static QString formatType(bool isDir, const QString &name);
  [[nodiscard]] static QString formatModified(const QDateTime &dt);
};
