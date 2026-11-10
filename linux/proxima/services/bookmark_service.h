#pragma once

#include <QString>
#include <QVector>
#include <expected>
#include <optional>
#include <string>

#include "models/bookmark.h"
#include "quark/infra/result/result.h"

namespace proxima {
class BookmarkService {
public:
  BookmarkService();

  [[nodiscard]] std::expected<QVector<PSBookmarkModel>, quark::MTCode>
  SelectAll() const;

  [[nodiscard]] bool ContainsUrl(const QString &url) const;

  void Upsert(const PSBookmarkModel &model);
  void RemoveByUrl(const QString &url);
  /** 存在则删除，否则插入；返回操作后是否仍收藏 */
  bool Toggle(const QString &url, const QString &kind);

private:
  std::string dbPath;
};
} // namespace proxima
