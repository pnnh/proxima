# Data Model: 列表视图 Finder 风格表头

**Feature**: [spec.md](./spec.md) | **Plan**: [plan.md](./plan.md) | **Research**: [research.md](./research.md)

本特性不引入持久化存储，以下均为内存中的 Swift 值类型/状态对象，对应 spec.md「Key Entities」一节。

## 1. `FileItem`（扩展既有结构体）

位置：`Kepler/Pages/MainPage.swift`，`struct FileItem: Identifiable`（现有）。

| 字段 | 类型 | 说明 | 来源 |
|------|------|------|------|
| `id` | `UUID` | 既有，不变 | — |
| `url` | `URL` | 既有，不变 | — |
| `name` | `String` | 既有，不变 | — |
| `isDirectory` | `Bool` | 既有，不变 | — |
| `icon` | `NSImage` | 既有，不变 | — |
| `fileSize` | `Int64?` | 新增。文件字节数；目录固定为 `nil`（表头「大小」列显示为 `--`） | `URLResourceValues.fileSize`（`.fileSizeKey`），无法读取时为 `nil` |
| `modificationDate` | `Date?` | 新增。最后修改时间；无法读取时为 `nil`（对应列显示 `--`） | `URLResourceValues.contentModificationDate`（`.contentModificationDateKey`） |
| `typeDescription` | `String` | 新增。系统本地化类型描述（如「文件夹」「PDF 文档」） | `URLResourceValues.localizedTypeDescription`（`.localizedTypeDescriptionKey`），无法读取时回退为空字符串 |

**校验规则**（对应 FR-004、FR-006、Edge Cases）：

- `isDirectory == true` 时，「大小」列渲染必须忽略 `fileSize`（即使系统意外返回非 nil 值），统一显示 `--`。
- `fileSize`/`modificationDate` 为 `nil` 时（权限受限等异常场景），对应列渲染为 `--`，不得导致整行渲染失败。
- `typeDescription` 为空字符串时，「类型」列渲染为 `--`，而非空白或崩溃。

**填充位置**：`loadFiles(from:)`（`PSMainPage`）与 `loadChildren()`（`FileTreeNode`）中，原先单独请求 `.isDirectoryKey` 的 `resourceValues(forKeys:)` 调用需扩展为一次性请求 `[.isDirectoryKey, .fileSizeKey, .contentModificationDateKey, .localizedTypeDescriptionKey]`，避免对同一 URL 多次系统调用。

## 2. `ColumnKey`（新增枚举）

表示四个可排序/可调整宽度的列。

```text
enum ColumnKey: name, size, modified, kind
```

| 取值 | 对应表头文案 | 排序比较字段 |
|------|--------------|--------------|
| `name` | 名称 | `FileItem.name`（`localizedCaseInsensitiveCompare`） |
| `size` | 大小 | `FileItem.fileSize`（`nil` 视为 `0` 或排在末尾，由实现阶段统一约定并在代码注释说明） |
| `modified` | 修改时间 | `FileItem.modificationDate`（`nil` 排在末尾） |
| `kind` | 类型 | `FileItem.typeDescription`（`localizedCaseInsensitiveCompare`） |

## 3. `ListColumnLayout`（新增 `ObservableObject`）

承载列宽与排序状态，生命周期与 `FileTreeView` 实例绑定（每次进入列表视图/切换目录时沿用同一实例，除非 `FileTreeView` 本身被重建）。

| 属性 | 类型 | 默认值（参考 Finder 典型取值，非强制像素规范） | 最小/最大宽度 |
|------|------|------|------|
| `nameWidth` | `CGFloat`（`@Published`） | 260 | 120 ~ 480 |
| `sizeWidth` | `CGFloat`（`@Published`） | 90 | 70 ~ 160 |
| `modifiedWidth` | `CGFloat`（`@Published`） | 160 | 120 ~ 260 |
| `kindWidth` | `CGFloat`（`@Published`） | 120 | 90 ~ 220 |
| `sortColumn` | `ColumnKey`（`@Published`） | `.name` | — |
| `sortAscending` | `Bool`（`@Published`） | `true` | — |

**状态转换规则**（对应 FR-010~FR-012）：

- 点击表头列 = `sortColumn` 当前值 → `sortAscending.toggle()`。
- 点击表头列 ≠ `sortColumn` 当前值 → `sortColumn = 该列`，`sortAscending = true`。
- 拖动分隔线 → 对应列宽度 `= min(max(拖动结果, 该列最小宽度), 该列最大宽度)`，与既有 `SidebarResizeHandle` 的边界钳制写法一致。

**生命周期与既有 `sortAscending`（`PSMainPage`）状态的关系**：`PSMainPage` 现有的工具栏排序按钮（`sortAscending` 布尔状态 + 图标切换）改为读写 `ListColumnLayout.sortAscending`（当 `sortColumn == .name` 时行为与现状完全一致）；`loadFiles(from:)` 的排序比较逻辑改为读取 `ListColumnLayout.sortColumn`/`sortAscending` 而非仅有的旧 `sortAscending`。

## 4. 实体关系

```text
PSMainPage
 └─ fileItems: [FileItem]            (loadFiles 产出，含新增三个字段)
 └─ ContentAreaView
     └─ FileTreeView (list 模式)
         └─ ListColumnLayout (@StateObject，本层创建并 environmentObject 注入)
         ├─ FileListHeaderView        (读取/写入 ListColumnLayout：显示列宽、排序箭头、响应点击与拖动)
         └─ FileTreeNode ×N (递归)     (读取 ListColumnLayout 的列宽渲染数据行对齐，不修改排序/宽度状态)
```

无跨实体的持久化关系；`ListColumnLayout` 与 `FileItem` 之间仅通过 `ColumnKey` 枚举做排序字段映射，不直接引用。
