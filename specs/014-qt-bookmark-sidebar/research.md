# Research: 014 侧栏收藏夹

## 1. favicon

**Decision**: `web` 行用 `Image` 加载 `https://www.google.com/s2/favicons?domain=<host>&sz=32`；`onStatusChanged === Error` 时显示通用 Canvas 地球/网页图标。离线或失败不阻塞。

**Rationale**: 「若能取到」；无需 WebEngine 钩子。

## 2. 过滤

**Decision**: `BookmarkViewModel.filterQuery`；`loadData`/`setFilterQuery` 时对 url 做 `contains(..., CaseInsensitive)`。

## 3. 取消收藏

**Decision**: 行右侧「×」调用 `removeBookmark(url)`（服务层 `RemoveByUrl` + reload + `bookmarksChanged`）。
