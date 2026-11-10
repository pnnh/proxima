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

QString BookmarkViewModel::filterQuery() const { return m_filterQuery; }

void BookmarkViewModel::setFilterQuery(const QString &query) {
  if (m_filterQuery == query) {
    return;
  }
  m_filterQuery = query;
  emit filterQueryChanged();
  rebuildVisible();
}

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

void BookmarkViewModel::removeBookmark(const QString &url) {
  const QString trimmed = url.trimmed();
  if (trimmed.isEmpty()) {
    return;
  }
  proxima::BookmarkService svc;
  svc.RemoveByUrl(trimmed);
  loadData();
  emit bookmarksChanged();
}

void BookmarkViewModel::loadData() {
  m_all.clear();
  const proxima::BookmarkService svc;
  auto selectResult = svc.SelectAll();
  if (selectResult.has_value()) {
    for (const auto &model : selectResult.value()) {
      QVector<QString> row;
      row.append(QString::fromStdString(model.URN));
      row.append(QString::fromStdString(model.Url));
      row.append(QString::fromStdString(model.Kind));
      m_all.append(row);
    }
  }
  rebuildVisible();
}

void BookmarkViewModel::rebuildVisible() {
  beginResetModel();
  m_visible.clear();
  const QString needle = m_filterQuery.trimmed();
  for (const auto &row : m_all) {
    if (needle.isEmpty() ||
        row.at(1).contains(needle, Qt::CaseInsensitive)) {
      m_visible.append(row);
    }
  }
  endResetModel();
}

int BookmarkViewModel::rowCount(const QModelIndex &parent) const {
  Q_UNUSED(parent);
  return static_cast<int>(m_visible.size());
}

QVariant BookmarkViewModel::data(const QModelIndex &index, int role) const {
  if (!index.isValid() || index.row() < 0 || index.row() >= m_visible.size()) {
    return {};
  }
  const auto &row = m_visible.at(index.row());
  const int offset = role - Qt::UserRole;
  if (offset < 0 || offset >= row.size()) {
    return {};
  }
  return row.at(offset);
}

QHash<int, QByteArray> BookmarkViewModel::roleNames() const {
  return dataNames;
}
