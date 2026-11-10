# Contract: 书签收藏

**特性**: 013-qt-bookmark-model  
**日期**: 2026-11-10

## 1. 持久化

- 表名：`bookmarks`
- 列：`uid`, `url`, `kind`, `created_at`（或等价）
- `url` UNIQUE（规范化后）
- 启动：确保表存在；`DROP TABLE IF EXISTS locations`（清空策略）

## 2. BookmarkViewModel（QML）

| API | 行为 |
|-----|------|
| roles: `uid`, `url`, `kind` | 列表展示 |
| `isStarred(url) → bool` | 当前是否已收藏 |
| `toggleBookmark(url, kind)` | 存在则删，否则加 |
| `reload()` | 重载列表 |

## 3. FilesPage

- 地址栏右侧星标：`toggleBookmark(activeSession.currentPath, derivedKind)`
- `derivedKind`：web / directory / file（见 research）
- 星标外观随 `isStarred(currentPath)` 更新（监听 path 变化与模型变化）
- 侧栏 `model: bookmarkViewModel`；点击 → `submitAddress(url)`

## 4. 非目标

新标签、搜索框、favicon、重命名 — 不在本契约。
