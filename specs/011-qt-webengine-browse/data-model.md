# Data Model: 011 嵌入式网页浏览

扩展 009 导航会话（不新增持久化）。

## NavigationSession（扩展）

| 字段 | 说明 |
|---|---|
| `contentKind` | `"file"` \| `"web"` |
| `currentPath` | 地址栏字符串：本地路径或 URL |
| `webBrowsingEnabled` | 运行时是否允许 web 提交 |
| `entries[]` | `{ kind, uri }` 历史 |
| `currentIndex` | 历史指针 |

## 状态流转（增量）

```text
submitAddress(https://…) 且 webBrowsingEnabled
  → kind=web, 记入历史, contentKind=web

submitAddress(本地路径)
  → kind=file（既有）

submitAddress(https) 且 !webBrowsingEnabled
  → Reject 提示不可用

resetTo(位置) / 侧栏
  → kind=file, contentKind=file

页内 URL 变化（用户导航）
  → 若 uri 变且 kind=web → 记入历史（截断前进）

goBack/goForward
  → 恢复 kind+uri，更新 contentKind 与 currentPath

reload
  → file: reloadRequested；web: webReloadRequested
```
