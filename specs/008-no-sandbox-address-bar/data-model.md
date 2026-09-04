# Data Model: 取消沙盒模式并新增地址栏导航

**输入**：[spec.md](./spec.md) Key Entities、[research.md](./research.md) §6、§11–§13（2026-09-04 第二轮追加）

本特性 **不引入任何新的持久化实体**，也不修改现有 SwiftData schema（原则 V：仅改动完成需求所必需的范围）。以下记录涉及的既有持久化实体（只读引用）与本特性新增的瞬态（内存态、不持久化）状态。

## 既有持久化实体（只读引用，不变更）

### 位置（`SavedFolder`）

来源：[SavedFolder.swift](../../macos/kepler/Kepler/Models/SavedFolder.swift)（SwiftData `@Model`，本地 SQLite 持久化）

| 字段 | 类型 | 说明 |
|---|---|---|
| `displayName` | `String` | 虚拟路径的匹配键与展示前缀（FR-005、FR-010）；**无唯一性约束**——多个"位置"可能同名，FR-010 规定重名时取列表首个匹配项 |
| `path` | `String` | 该"位置"对应的实际根目录路径（末次已知值） |
| `bookmarkData` | `Data` | 安全作用域书签；本特性无沙盒切换后其持久化必要性下降，但结构不变，不在本特性范围内改动 |
| `addedAt` | `Date` | 决定 `@Query(sort: \SavedFolder.addedAt)` 的既有列表顺序，即 FR-010"位置列表当前顺序"的排序依据 |

**验证规则**（沿用现有实现，不新增）：无。

**状态流转**：无变化（增删仍走既有 `openFolder()` / `removeSavedFolder(_:)`）。

## 本特性新增的瞬态状态（仅存在于 `PSMainPage` 视图内存中，不持久化）

### 虚拟路径（Virtual Path，派生值，非独立存储字段）

由当前 `currentDirectory`（`URL`）与 `selectedFolderID` 对应的 `SavedFolder` 在渲染时**实时计算**得到的展示字符串，格式 `<位置显示名称>/子目录1/子目录2`（FR-005–FR-007）。不作为独立 `@State` 持久存储——每次 `currentDirectory` 变化时重新派生，避免与真实浏览状态不一致。

**推导规则**：见 [research.md §6](./research.md#6-虚拟路径解析算法)（解析方向）；展示方向为其逆过程——取 `currentDirectory.path` 相对于所选"位置" `path` 的剩余路径分量，逐级拼接。

### 地址栏编辑状态

| 字段（建议） | 类型 | 说明 |
|---|---|---|
| `isAddressBarEditing` | `Bool` | 是否处于可编辑态（FR-008）；地址栏点击置 true，提交/ESC/外部导航变化置 false |
| `addressBarDraft` | `String` | 编辑态下的草稿文本；进入编辑态时预填当前虚拟路径，提交时作为解析输入 |

**状态流转**：

```text
[非编辑态] --点击地址栏(FR-008)--> [编辑态，draft = 当前虚拟路径]
[编辑态] --回车，解析成功(FR-009/010/011)--> [非编辑态，展示新目录虚拟路径]（FR-016）
[编辑态] --回车，解析失败(FR-011/012/014/019)--> [编辑态保持不变，内容区显示错误]（当前浏览目录不变）
[编辑态] --ESC(FR-015)--> [非编辑态，draft 丢弃，展示当前目录虚拟路径]
[编辑态] --外部导航变化(FR-020)--> [非编辑态，draft 强制丢弃，展示新目录虚拟路径]
```

**验证规则**：提交时的输入校验规则见 [research.md §6](./research.md#6-虚拟路径解析算法)（对应 FR-009–FR-012、FR-019）。

### 侧边栏高亮（复用既有 `selectedFolderID`，2026-09-04 第二轮追加）

不新增字段——`selectedFolderID`（既有 `@State`）本身即侧边栏高亮的唯一数据来源（`SidebarView` 按 `folder.id == selectedFolderID` 渲染每行高亮）。地址栏解析结果（虚拟路径分支携带的命中"位置"、绝对路径分支恒为空）据此写回 `selectedFolderID`：

```text
虚拟路径跳转命中"位置" X → selectedFolderID = X.id（FR-026）
绝对路径跳转成功       → selectedFolderID = nil（FR-027，不论落点是否在某位置范围内）
```

### 收藏星标状态（派生值，2026-09-04 第二轮追加）

| 派生属性（建议） | 类型 | 说明 |
|---|---|---|
| 星标可用性 | `Bool` | `currentDirectory != nil`（FR-023） |
| 星标填充状态 | `Bool` | `savedFolders.contains { $0.path == currentDirectory?.path }`（按路径精确匹配，FR-024） |

不引入独立状态字段；点击后的添加/移除直接调用既有 `openFolder()` 书签创建模式（[research.md §13](./research.md#13-收藏添加移除位置实现方式fr-025)）与 `removeSavedFolder(_:)`，触发源为 `currentDirectory` 而非 `NSOpenPanel` 选中的 URL。
