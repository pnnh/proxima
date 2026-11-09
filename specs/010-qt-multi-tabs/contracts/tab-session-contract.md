# Contract: 多标签与活动会话绑定

**类型**：应用内 UI/状态契约  
**范围**：FR-001–FR-011  
**排除**：网页标签、远程 FS、标签持久化

## 不变量

1. `tabs.length >= 1` 始终成立。
2. `active` 始终指向 `tabs` 中某一元素。
3. 地址栏展示文本 ≡ `active.session.currentPath`（非编辑态）。
4. `canGoBack` / `canGoForward` / `reload` / `submitAddress` / `resetTo` / `navigateTo` 的接收者 ≡ `active.session`。

## 操作

| 操作 | 前置 | 结果 |
|---|---|---|
| `addTab()` | 无 | 新 Tab（独立 session，初始目录按 Assumptions）；`active`→新 Tab；退出地址栏编辑 |
| `activate(id)` | id 存在 | `active`→该 Tab；退出地址栏编辑；内容区换绑 |
| `close(id)` | `tabs.length > 1` 且 id 存在 | 移除该 Tab；若为 active 则按「先右后左」选新 active |
| `close(id)` | `tabs.length == 1` | NoOp（不移除） |
| 侧栏 `resetTo(path)` | — | 仅 `active.session.resetTo(path)` |
| 列表进入 / 地址栏提交 | — | 仅作用于 `active.session` |

## 标题

`title = basename(session.currentPath)`；路径为文件系统根时标题为 `/` 或「根目录」（实现二选一，须非空）。

## 与 009 契约关系

活动标签上的地址栏提交/取消/历史语义继续遵循 [`../009-qt-shell-navigation/contracts/local-path-navigation-contract.md`](../009-qt-shell-navigation/contracts/local-path-navigation-contract.md)。
