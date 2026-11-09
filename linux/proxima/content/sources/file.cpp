#include "file.h"

#include <QUrl>
#include <quark/services/filesystem/filesystem.h>

FileViewModel::FileViewModel(QObject *parent)
  : QAbstractListModel(parent) {
  int role = Qt::UserRole;
  dataNames.insert(role++, "uid");
  dataNames.insert(role++, "name");
  dataNames.insert(role++, "path");
  m_parentPath = QString::fromStdString(quark::UserHomeDirectory());

  loadData();
}

FileViewModel::~FileViewModel() = default;

bool FileViewModel::directories() const { return this->m_directories; }

void FileViewModel::setDirectories(const bool &directories) {
  this->m_directories = directories;
  loadData();
}

bool FileViewModel::files() const { return this->m_files; }

void FileViewModel::setFiles(const bool &files) {
  this->m_files = files;
  loadData();
}

QString FileViewModel::parentPath() const { return this->m_parentPath; }

QString FileViewModel::lastError() const { return m_lastError; }

void FileViewModel::clearError() { setLastError({}); }

void FileViewModel::setLastError(const QString &message) {
  if (m_lastError == message) {
    return;
  }
  m_lastError = message;
  emit lastErrorChanged();
}

void FileViewModel::reload() { loadData(); }

void FileViewModel::setParentPath(const QString &parentPath) {
  // Convert file:// URL to a local path if needed
  QString localPath = QUrl(parentPath).isLocalFile()
                        ? QUrl(parentPath).toLocalFile()
                        : parentPath;
  this->m_parentPath = localPath;
  loadData();
}

void FileViewModel::loadData() {
  qDebug() << "loadData";
  if (m_parentPath.isEmpty()) {
    return;
  }
  auto options = quark::filesystem::MTFileServerBusiness::SelectFilesOptions();
  options.directories = this->m_directories;
  options.files = this->m_files;

  auto selectResult = quark::filesystem::MTFileServerBusiness::selectFilesVector(
    this->m_parentPath.toStdString(), options);
  if (!selectResult.has_value()) {
    setLastError(QStringLiteral("无法加载目录内容"));
    beginResetModel();
    dataList.clear();
    endResetModel();
    return;
  }

  clearError();
  beginResetModel();
  dataList.clear();
  auto fileList = selectResult.value();

  for (auto &model: fileList) {
    auto dataPtr = FileViewData();

    QString uid = QString::fromStdString(model.URN);
    QString name = QString::fromStdString(model.Name);
    QString path = QString::fromStdString(model.Path);

    dataPtr.append(uid);
    dataPtr.append(name);
    dataPtr.append(path);
    dataList.append(dataPtr);
  }
  endResetModel();
}

int FileViewModel::rowCount(const QModelIndex &parent) const {
  auto size = dataList.size();
  return static_cast<int>(size);
}

QVariant FileViewModel::data(const QModelIndex &index, int role) const {
  FileViewData dataPtr = dataList[index.row()];
  const auto &value = dataPtr.at(role - Qt::UserRole);
  return value;
}

QHash<int, QByteArray> FileViewModel::roleNames() const { return dataNames; }
