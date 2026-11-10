# Contract: 侧栏收藏夹 UI

## BookmarkViewModel 扩展

| API | 行为 |
|-----|------|
| `filterQuery` (property) | 设值后刷新可见列表 |
| `removeBookmark(url)` | 删除并 `bookmarksChanged` |

## FilesPage 侧栏

- 顶部：搜索框
- 行：图标 | URL(elide+ToolTip) | 取消按钮
- 单击行主体：`submitAddress(url)`（× 不触发打开）
