# Data Model: 书签

**特性**: 013-qt-bookmark-model  
**日期**: 2026-11-10

## Bookmark

| 字段 | 类型 | 说明 |
|------|------|------|
| uid | string (PK) | 唯一 ID |
| url | string | 规范地址（本地绝对路径或 http(s)） |
| kind | string | `directory` \| `file` \| `web` |
| created_at | string/integer | 创建时间（可选，便于排序） |

**唯一性**: `url` 在规范化后唯一（可用 UNIQUE INDEX）。

## 关系

- 侧栏 ListView ← BookmarkViewModel ← BookmarkService ← SQLite `bookmarks`
- 星标状态：`contains(normalize(currentPath))`

## 生命周期

```text
toggle(url, kind):
  if exists(url) → delete
  else → insert
  reload model; emit starredChanged
```

## 废弃

- `locations` 表：启动时 drop（或不读）；不再作为侧栏源。
