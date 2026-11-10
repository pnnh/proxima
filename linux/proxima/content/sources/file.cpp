#include "file.h"

#include <QFileInfo>
#include <QLocale>
#include <QUrl>
#include <quark/services/filesystem/filesystem.h>

FileViewModel::FileViewModel(QObject *parent) : QAbstractListModel(parent) {
  m_parentPath = QString::fromStdString(quark::UserHomeDirectory());
  loadData();
}

FileViewModel::~FileViewModel() = default;

bool FileViewModel::directories() const { return m_directories; }

void FileViewModel::setDirectories(const bool &directories) {
  m_directories = directories;
  loadData();
}

bool FileViewModel::files() const { return m_files; }

void FileViewModel::setFiles(const bool &files) {
  m_files = files;
  loadData();
}

QString FileViewModel::parentPath() const { return m_parentPath; }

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
  QString localPath = QUrl(parentPath).isLocalFile()
                          ? QUrl(parentPath).toLocalFile()
                          : parentPath;
  m_parentPath = localPath;
  loadData();
}

std::unique_ptr<FileViewModel::FileEntry>
FileViewModel::makeEntry(const QString &uid, const QString &name,
                         const QString &path, bool isDir, int depth,
                         FileEntry *parent) {
  auto entry = std::make_unique<FileEntry>();
  entry->uid = uid;
  entry->name = name;
  entry->path = path;
  entry->isDir = isDir;
  entry->depth = depth;
  entry->parent = parent;
  const QFileInfo info(path);
  entry->modified = info.lastModified();
  entry->sizeBytes = isDir ? -1 : info.size();
  return entry;
}

QString FileViewModel::formatSize(qint64 bytes) {
  if (bytes < 0) {
    return QStringLiteral("--");
  }
  return QLocale::system().formattedDataSize(bytes);
}

QString FileViewModel::formatType(bool isDir, const QString &name) {
  if (isDir) {
    return QObject::tr("文件夹");
  }
  const int dot = name.lastIndexOf(QLatin1Char('.'));
  if (dot > 0 && dot < name.size() - 1) {
    return name.mid(dot + 1).toUpper() + QObject::tr(" 文件");
  }
  return QObject::tr("文件");
}

QString FileViewModel::formatModified(const QDateTime &dt) {
  if (!dt.isValid()) {
    return QStringLiteral("--");
  }
  return QLocale::system().toString(dt, QLocale::ShortFormat);
}

bool FileViewModel::loadChildren(FileEntry *entry) {
  if (!entry || !entry->isDir) {
    return false;
  }
  if (entry->childrenLoaded) {
    return true;
  }

  auto options = quark::filesystem::MTFileServerBusiness::SelectFilesOptions();
  options.directories = m_directories;
  options.files = m_files;

  auto selectResult =
      quark::filesystem::MTFileServerBusiness::selectFilesVector(
          entry->path.toStdString(), options);
  if (!selectResult.has_value()) {
    setLastError(tr("无法加载目录内容"));
    entry->childrenLoaded = true;
    return false;
  }

  clearError();
  entry->children.clear();
  for (auto &model : selectResult.value()) {
    entry->children.push_back(makeEntry(
        QString::fromStdString(model.URN), QString::fromStdString(model.Name),
        QString::fromStdString(model.Path), model.IsDir, entry->depth + 1,
        entry));
  }
  entry->childrenLoaded = true;
  return true;
}

void FileViewModel::appendVisibleRecursive(FileEntry *entry) {
  if (!entry) {
    return;
  }
  m_visible.append(entry);
  if (entry->isDir && entry->expanded) {
    for (const auto &child : entry->children) {
      appendVisibleRecursive(child.get());
    }
  }
}

void FileViewModel::rebuildVisible() {
  m_visible.clear();
  for (const auto &root : m_roots) {
    appendVisibleRecursive(root.get());
  }
}

void FileViewModel::loadData() {
  if (m_parentPath.isEmpty()) {
    return;
  }

  auto options = quark::filesystem::MTFileServerBusiness::SelectFilesOptions();
  options.directories = m_directories;
  options.files = m_files;

  auto selectResult =
      quark::filesystem::MTFileServerBusiness::selectFilesVector(
          m_parentPath.toStdString(), options);

  beginResetModel();
  m_roots.clear();
  m_visible.clear();

  if (!selectResult.has_value()) {
    setLastError(tr("无法加载目录内容"));
    endResetModel();
    return;
  }

  clearError();
  for (auto &model : selectResult.value()) {
    m_roots.push_back(makeEntry(
        QString::fromStdString(model.URN), QString::fromStdString(model.Name),
        QString::fromStdString(model.Path), model.IsDir, 0, nullptr));
  }
  rebuildVisible();
  endResetModel();
}

void FileViewModel::toggleExpanded(int row) {
  if (row < 0 || row >= m_visible.size()) {
    return;
  }
  FileEntry *entry = m_visible.at(row);
  if (!entry || !entry->isDir) {
    return;
  }

  if (entry->expanded) {
    // 收起：移除紧随其后的更深层级可见行
    int removeStart = row + 1;
    int removeCount = 0;
    for (int i = removeStart; i < m_visible.size(); ++i) {
      if (m_visible.at(i)->depth <= entry->depth) {
        break;
      }
      ++removeCount;
    }
    entry->expanded = false;
    if (removeCount > 0) {
      beginRemoveRows(QModelIndex(), removeStart, removeStart + removeCount - 1);
      m_visible.remove(removeStart, removeCount);
      endRemoveRows();
    }
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx, {ExpandedRole});
    return;
  }

  if (!loadChildren(entry)) {
    const QModelIndex idx = index(row);
    emit dataChanged(idx, idx, {ExpandedRole});
    return;
  }

  entry->expanded = true;
  QVector<FileEntry *> toInsert;
  const auto collectOpenSubtree = [](auto &&self, FileEntry *node,
                                     QVector<FileEntry *> &out) -> void {
    if (!node) {
      return;
    }
    out.append(node);
    if (node->isDir && node->expanded) {
      for (const auto &child : node->children) {
        self(self, child.get(), out);
      }
    }
  };
  for (const auto &child : entry->children) {
    collectOpenSubtree(collectOpenSubtree, child.get(), toInsert);
  }
  if (!toInsert.isEmpty()) {
    const int insertAt = row + 1;
    beginInsertRows(QModelIndex(), insertAt, insertAt + toInsert.size() - 1);
    for (int i = 0; i < toInsert.size(); ++i) {
      m_visible.insert(insertAt + i, toInsert.at(i));
    }
    endInsertRows();
  }
  const QModelIndex idx = index(row);
  emit dataChanged(idx, idx, {ExpandedRole});
}

int FileViewModel::rowCount(const QModelIndex &parent) const {
  if (parent.isValid()) {
    return 0;
  }
  return m_visible.size();
}

QHash<int, QByteArray> FileViewModel::roleNames() const {
  return {
      {UidRole, "uid"},
      {NameRole, "name"},
      {PathRole, "path"},
      {IsDirRole, "isDir"},
      {DepthRole, "depth"},
      {ExpandedRole, "expanded"},
      {TypeTextRole, "typeText"},
      {ModifiedTextRole, "modifiedText"},
      {SizeTextRole, "sizeText"},
  };
}

QVariant FileViewModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= m_visible.size()) {
    return {};
  }
  const FileEntry *entry = m_visible.at(index.row());
  switch (role) {
  case UidRole:
    return entry->uid;
  case NameRole:
    return entry->name;
  case PathRole:
    return entry->path;
  case IsDirRole:
    return entry->isDir;
  case DepthRole:
    return entry->depth;
  case ExpandedRole:
    return entry->expanded;
  case TypeTextRole:
    return formatType(entry->isDir, entry->name);
  case ModifiedTextRole:
    return formatModified(entry->modified);
  case SizeTextRole:
    return formatSize(entry->sizeBytes);
  default:
    return {};
  }
}
