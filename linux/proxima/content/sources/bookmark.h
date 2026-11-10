#pragma once

#include <QAbstractListModel>
#include <QString>
#include <QVector>
#include <QtQml/qqmlregistration.h>

class BookmarkViewModel : public QAbstractListModel {
  Q_OBJECT
  QML_ELEMENT

public:
  explicit BookmarkViewModel(QObject *parent = nullptr);
  ~BookmarkViewModel() override;

  BookmarkViewModel(const BookmarkViewModel &) = delete;
  BookmarkViewModel &operator=(const BookmarkViewModel &) = delete;

  [[nodiscard]] int rowCount(const QModelIndex &parent) const override;
  [[nodiscard]] QHash<int, QByteArray> roleNames() const override;
  [[nodiscard]] QVariant data(const QModelIndex &index,
                              int role) const override;

  Q_INVOKABLE void reload();
  Q_INVOKABLE bool isStarred(const QString &url) const;
  Q_INVOKABLE bool toggleBookmark(const QString &url, const QString &kind);

signals:
  void bookmarksChanged();

private:
  void loadData();
  QHash<int, QByteArray> dataNames;
  QVector<QVector<QString>> dataList; // uid, url, kind
};
