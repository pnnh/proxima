#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>
#include <QtQml/qqmlregistration.h>

class BookmarkViewModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT

  Q_PROPERTY(QString filterQuery READ filterQuery WRITE setFilterQuery NOTIFY
               filterQueryChanged)

public:
  explicit BookmarkViewModel(QObject *parent = nullptr);
  ~BookmarkViewModel() override;

  BookmarkViewModel(const BookmarkViewModel &) = delete;
  BookmarkViewModel &operator=(const BookmarkViewModel &) = delete;

  [[nodiscard]] QString filterQuery() const;
  void setFilterQuery(const QString &query);

  [[nodiscard]] int rowCount(const QModelIndex &parent) const override;
  [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
  [[nodiscard]] QVariant data(const QModelIndex &index,
                              int role) const override;

  Q_INVOKABLE void reload();
  Q_INVOKABLE bool isStarred(const QString &url) const;
  Q_INVOKABLE bool toggleBookmark(const QString &url, const QString &kind);
  Q_INVOKABLE void removeBookmark(const QString &url);

signals:
  void bookmarksChanged();
  void filterQueryChanged();

private:
  void loadData();
  void rebuildVisible();

  QHash<int, QByteArray> dataNames;
  QVector<QVector<QString>> m_all;     // uid, url, kind
  QVector<QVector<QString>> m_visible; // 过滤后
  QString m_filterQuery;
};
