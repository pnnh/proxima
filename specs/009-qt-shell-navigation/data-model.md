# Data Model: Qt 文件壳本地导航（地址栏与历史）

**输入**：[spec.md](./spec.md) Key Entities、[research.md](./research.md)

本特性 **不引入新的持久化表或 schema 变更**。侧栏「位置」继续使用既有 SQLite 实体；导航相关状态为会话内瞬态。

## 既有持久化实体（只读复用，不变更结构）

### 位置（Location）

来源：既有 `LocationViewModel` / `LocationService`（SQLite `locations`）

| 概念字段 | 说明 |
|---|---|
| 显示/列表项 | 侧栏展示用 |
| 根路径 | 本地目录绝对路径；选中后作为浏览根 |

**与本特性关系**：选中位置 → 将浏览目录设为该根路径，并**重置**导航历史（沿用现有 `changePath` 语义，对应 FR-012 的「新根导航」）。

## 本特性瞬态状态（不持久化）

### 浏览目录（Browsing Directory）

| 字段（逻辑） | 说明 |
|---|---|
| `currentPath` | 内容区当前本地目录路径（规范化后的展示/加载路径） |

与 `FileViewModel.parentPath` 应对齐；地址栏非编辑态文本派生自 `currentPath`。

### 导航历史（Navigation History）

| 字段（逻辑） | 说明 |
|---|---|
| `entries` | 有序本地路径列表 |
| `currentIndex` | 当前项下标 |

**派生**：

- `canGoBack` ≡ `currentIndex > 0`
- `canGoForward` ≡ `currentIndex >= 0 && currentIndex < entries.length - 1`

**状态流转**：

```text
[初始] 选中位置或首次落地路径 P
  → entries=[P], currentIndex=0

[进入子目录 / 地址栏成功跳转 / 其它非前进导航到 Q]
  → 截断 entries 在 currentIndex 之后的部分
  → 追加 Q，currentIndex 指向 Q

[后退]
  → currentIndex--（若 canGoBack），currentPath = entries[currentIndex]

[前进]
  → currentIndex++（若 canGoForward），currentPath = entries[currentIndex]

[刷新]
  → currentPath 不变；重新加载该目录列表
  → 若路径失效 → 保持路径展示策略按 FR-011，并给出失败提示
```

### 地址栏编辑状态

| 字段（逻辑） | 说明 |
|---|---|
| `isEditing` | 是否编辑态 |
| `draft` | 编辑草稿文本 |

**状态流转**：

```text
[非编辑] --激活--> [编辑，draft=currentPath 展示文本]
[编辑] --确认且解析成功--> [非编辑，currentPath 更新]
[编辑] --确认且解析失败--> [保持编辑或仍显示 draft；目录不变；提示错误]
[编辑] --取消(ESC)--> [非编辑，draft 丢弃，显示 currentPath]
[编辑] --外部导航改变 currentPath--> [非编辑，draft 丢弃，显示新 currentPath]
```

### 错误提示（瞬态）

| 字段（逻辑） | 说明 |
|---|---|
| `lastError` / 等效 | 最近一次导航或刷新失败的用户可见消息；成功导航后可清除 |

不持久化；具体 UI 绑定为内部细节。

## 验证规则（逻辑层）

- 提交路径经规范化后必须指向**存在的目录**且可访问，否则拒绝（FR-007）。
- 空/空白输入 → 不跳转（FR-007）。
- 历史条目仅含本地目录路径字符串；本特性不含 web/远程 URI。
