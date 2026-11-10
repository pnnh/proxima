#include "bookmark.h"

#include "services/bookmark_service.h"

BookmarkViewModel::BookmarkViewModel(QObject *parent)
    : QAbstractListModel(parent) {
  int role = Qt::UserRole;
  dataNames.insert(role++, "uid");
  dataNames.insert(role++, "url");
  dataNames.insert(role++, "kind");
  loadData();
}

BookmarkViewModel::~BookmarkViewModel() = default;

void BookmarkViewModel::reload() { loadData(); }

bool BookmarkViewModel::isStarred(const QString &url) const {
  if (url.trimmed().isEmpty()) {
    return false;
  }
  const proxima::BookmarkService svc;
  return svc.ContainsUrl(url.trimmed());
}

bool BookmarkViewModel::toggleBookmark(const QString &url,
                                       const QString &kind) {
  const QString trimmed = url.trimmed();
  if (trimmed.isEmpty() || kind.trimmed().isEmpty()) {
    return false;
  }
  proxima::BookmarkService svc;
  const bool starred = svc.Toggle(trimmed, kind.trimmed());
  loadData();
  emit bookmarksChanged();
  return starred;
}

void BookmarkViewModel::loadData() {
  beginResetModel();
  dataList.clear();
  const proxima::BookmarkService svc;
  auto selectResult = svc.SelectAll();
  if (selectResult.has_value()) {
    for (const auto &model : selectResult.value()) {
      QVector<QString> row;
      row.append(QString::fromStdString(model.URN));
      row.append(QString::fromStdString(model.Url));
      row.append(QString::fromStdString(model.Kind));
      dataList.append(row);
    }
  }
  endResetModel();
}

int BookmarkViewModel::rowCount(const QModelIndex &parent) const {
  Q_UNUSED(parent);
  return static_cast<int>(dataList.size());
}

QVariant BookmarkViewModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= dataList.size()) {
    return {};
  }
  const auto &row = dataList.at(index.row());
  const int offset = role - Qt::UserRole;
  if (offset < 0 || offset >= row.size()) {
    return {};
  }
  return row.at(offset);
}

QHash<int, QByteArray> BookmarkViewModel::roleNames() const {
  return dataNames;
}
