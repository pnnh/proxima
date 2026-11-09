# Data Model: Qt 文件壳多标签会话

本特性不新增持久化表。全部为会话内瞬态状态。

## 标签（Tab）

| 字段（逻辑） | 说明 |
|---|---|
| `id` | 标签唯一标识（会话内） |
| `title` | 展示标题（由导航会话 `currentPath` 末段派生） |
| `session` | 独立 `NavigationSession` 实例 |

## 标签组（Tab Strip）

| 字段（逻辑） | 说明 |
|---|---|
| `tabs` | 有序 Tab 列表，长度 ≥ 1 |
| `activeIndex` / `activeId` | 当前活动标签 |

**派生**：

- `activeSession` ≡ 活动标签的 `session`
- `canCloseActive` ≡ `tabs.length > 1`
- chrome（地址栏/后退/前进/刷新/错误条）绑定 `activeSession`

## 状态流转

```text
[启动] → tabs=[Tab0], active=Tab0
[新建] → 追加 TabN（新 NavigationSession）, active=TabN；若原标签在编辑地址则退出编辑
[切换到 Ti] → active=Ti；丢弃地址栏草稿；内容区绑定 Ti.session
[关闭 Tj]（len>1）→ 移除 Tj；若 Tj 为 active → 按 Assumptions 选右邻否则左邻为 active
[关闭唯一标签] → 拒绝（no-op）
[活动会话 currentPath 变化] → 更新该标签 title
```

## 与 009 实体关系

- 每个 Tab.session 即 009 的导航会话模型（路径、历史、lastError、reload）。
- 009 的地址栏编辑状态（`isEditing`/`draft`）仍为 FilesPage 级 UI 状态，随活动标签切换按 FR/Assumptions 丢弃。
