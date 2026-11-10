#include "bookmark_service.h"

#include "UserService.h"
#include "quark/infra/utils/md5.h"
#include "quark/services/database/sqlite_service.h"

#include <QDateTime>
#include <iostream>

proxima::BookmarkService::BookmarkService() {
  auto appDir = UserService::EnsureApplicationDirectory("/Polaris/Index");
  dbPath = appDir.toStdString() + "/Library.db";

  auto sqliteService = quark::MTSqliteService(dbPath);
  // 清空旧 locations（013 FR-008）
  sqliteService.runSql("drop table if exists locations");

  const std::string createSql{
      "create table if not exists bookmarks("
      "uid varchar primary key not null,"
      "url varchar(1024) not null unique,"
      "kind varchar(32) not null,"
      "created_at varchar(64) not null)"};
  if (!sqliteService.runSql(createSql)) {
    throw std::runtime_error("create table bookmarks error");
  }
  sqliteService.runSql(
      "create index if not exists index_bookmarks_url on bookmarks(url)");
}

std::expected<QVector<proxima::PSBookmarkModel>, quark::MTCode>
proxima::BookmarkService::SelectAll() const {
  QVector<PSBookmarkModel> list;
  auto sqliteService = quark::MTSqliteService(dbPath);
  auto sqlResult = sqliteService.runSql(
      "select * from bookmarks order by created_at desc");
  if (!sqlResult) {
    return std::unexpected(quark::MTCode::SqlSelectFailed);
  }
  for (int i = 0; i < sqlResult->getRowCount(); ++i) {
    auto row = sqlResult->getRow(i);
    PSBookmarkModel model;
    model.URN = row->getColumn("uid")->getStringValue();
    model.Url = row->getColumn("url")->getStringValue();
    model.Kind = row->getColumn("kind")->getStringValue();
    model.CreatedAt = row->getColumn("created_at")->getStringValue();
    list.push_back(model);
  }
  return list;
}

bool proxima::BookmarkService::ContainsUrl(const QString &url) const {
  auto sqliteService = quark::MTSqliteService(dbPath);
  auto cmd = sqliteService.createCommand(
      "select uid from bookmarks where url = :url limit 1");
  if (!cmd) {
    return false;
  }
  cmd->BindString(":url", url.toStdString());
  auto result = cmd->Run();
  return result && result->getRowCount() > 0;
}

void proxima::BookmarkService::Upsert(const PSBookmarkModel &model) {
  auto sqliteService = quark::MTSqliteService(dbPath);
  auto cmd = sqliteService.createCommand(
      "insert into bookmarks(uid, url, kind, created_at)"
      " values(:uid, :url, :kind, :created_at)"
      " on conflict(url) do update set kind = excluded.kind");
  if (!cmd) {
    throw std::runtime_error("bookmarks upsert createCommand error");
  }
  cmd->BindString(":uid", model.URN);
  cmd->BindString(":url", model.Url);
  cmd->BindString(":kind", model.Kind);
  cmd->BindString(":created_at", model.CreatedAt);
  if (!cmd->Run()) {
    throw std::runtime_error("bookmarks upsert run error");
  }
}

void proxima::BookmarkService::RemoveByUrl(const QString &url) {
  auto sqliteService = quark::MTSqliteService(dbPath);
  auto cmd =
      sqliteService.createCommand("delete from bookmarks where url = :url");
  if (!cmd) {
    throw std::runtime_error("bookmarks delete createCommand error");
  }
  cmd->BindString(":url", url.toStdString());
  cmd->Run();
}

bool proxima::BookmarkService::Toggle(const QString &url,
                                      const QString &kind) {
  if (url.trimmed().isEmpty()) {
    return false;
  }
  if (ContainsUrl(url)) {
    RemoveByUrl(url);
    return false;
  }
  PSBookmarkModel model;
  model.URN = quark::calcMd5(url.toStdString(), true);
  model.Url = url.toStdString();
  model.Kind = kind.toStdString();
  model.CreatedAt =
      QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();
  Upsert(model);
  return true;
}
