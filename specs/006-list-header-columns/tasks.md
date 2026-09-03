---

description: "Task list template for feature implementation"
---

# Tasks: 列表视图 Finder 风格表头

**Input**: Design documents from `/specs/006-list-header-columns/`

**Prerequisites**: [plan.md](./plan.md)（必需）、[spec.md](./spec.md)（必需，用户故事）、[research.md](./research.md)、[data-model.md](./data-model.md)、[quickstart.md](./quickstart.md)

**Tests**: 本特性不新增自动化测试任务 —— `research.md` 第 7 节已确认 `Kepler.xcodeproj` 当前无 XCTest Target，且用户需求未要求引入测试基础设施；验证改为按 `quickstart.md` 场景手动执行，作为各用户故事的独立验证方式。

**语言（宪章原则 I）**：任务描述使用简体中文；文件路径、符号名、命令保留英文。

**Organization**: 任务按用户故事分组，便于每个故事独立实现与验证。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（不同文件或互不冲突的独立活动，无依赖）
- **[Story]**: 所属用户故事（US1/US2/US3）

## 重要说明：单文件改动，[P] 标记极少

依据 `plan.md`「Structure Decision」，本特性的**全部**代码改动集中在同一个文件 `macos/kepler/Kepler/Pages/MainPage.swift`（新增结构体 + 修改既有 `FileItem`/`loadFiles`/`loadChildren`/`FileTreeView`/`FileTreeNode`）。同一文件内的顺序编辑任务之间天然存在潜在冲突，**不标记为 `[P]`**，即使概念上相对独立；`[P]` 仅用于确实互不冲突的非代码活动（如同时进行的手动验证与自查）。

## Path Conventions

本仓库为多平台单体仓库；本特性路径固定为：

- 实现文件：`macos/kepler/Kepler/Pages/MainPage.swift`
- 验证依据：`specs/006-list-header-columns/quickstart.md`
- 构建命令：`cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`

---

## Phase 1: Setup

**Purpose**: 确认改动前的工程基线可正常构建，避免把既有问题误判为本特性引入的回归

- [X] T001 运行 `cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`，确认改动前基线 `BUILD SUCCEEDED`，记录为后续对比基准

---

## Phase 2: Foundational（阻塞性前置任务）

**Purpose**: 三个用户故事共同依赖的数据模型扩展与状态基础设施

**⚠️ CRITICAL**: 本阶段全部完成前，不得开始任何用户故事的任务

- [X] T002 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `struct FileItem` 中新增三个字段：`fileSize: Int64?`、`modificationDate: Date?`、`typeDescription: String`（对应 `data-model.md` 第 1 节）
- [X] T003 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage.loadFiles(from:)` 中，将 `resourceValues(forKeys:)` 调用扩展为一次性读取 `[.isDirectoryKey, .fileSizeKey, .contentModificationDateKey, .localizedTypeDescriptionKey]`，并用读取结果构造 `FileItem` 的新增字段（读取失败时对应字段为 `nil`/空字符串）（依赖 T002）
- [X] T004 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileTreeNode.loadChildren()` 中，同步扩展 `resourceValues(forKeys:)` 调用并填充 `FileItem` 新增字段，与 T003 保持一致的读取 key 与容错方式（依赖 T002）
- [X] T005 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增 `enum ColumnKey`（取值 `name`/`size`/`modified`/`kind`，附带对应的表头中文文案：名称/大小/修改时间/类型，对应 `data-model.md` 第 2 节）
- [X] T006 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增 `final class ListColumnLayout: ObservableObject`，包含 `@Published` 的四列宽度（`nameWidth`/`sizeWidth`/`modifiedWidth`/`kindWidth`，默认值 260/90/160/120）、对应最小/最大宽度常量（120~480 / 70~160 / 120~260 / 90~220）、`@Published var sortColumn: ColumnKey = .name`、`@Published var sortAscending: Bool = true`（对应 `data-model.md` 第 3 节）（依赖 T005）
- [X] T007 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileTreeView` 中新增 `@StateObject private var columnLayout = ListColumnLayout()`，并对 `body` 顶层视图施加 `.environmentObject(columnLayout)`，使其注入 `FileTreeView` 自身及递归的 `FileTreeNode` 子树（依赖 T006）

**Checkpoint**: 基础数据字段与列状态对象就绪，可以开始用户故事实现

---

## Phase 3: User Story 1 - 列表视图显示分栏表头 (Priority: P1) 🎯 MVP

**Goal**: 列表视图上方展示「名称/大小/修改时间/类型」表头（列间竖直分隔线），下方每行数据与表头对齐，大小/时间友好格式化，类型显示系统本地化描述

**Independent Test**: 按 `quickstart.md`「场景 A — 表头展示与数据对齐」手动验证：切换列表视图后表头四列齐全、数据对齐、友好格式化正确、空文件夹与目录行「大小」列显示 `--`

### Implementation for User Story 1

- [X] T008 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中为 `FileItem` 新增计算属性（如 `formattedSize: String`），基于 `ByteCountFormatter`（`countStyle = .file`）格式化 `fileSize`；`isDirectory == true` 或 `fileSize == nil` 时返回 `"--"`（依赖 T002）
- [X] T009 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中为 `FileItem` 新增计算属性（如 `formattedModificationDate: String`），基于 `DateFormatter`（`dateStyle = .medium`、`timeStyle = .short`）格式化 `modificationDate`；为 `nil` 时返回 `"--"`（依赖 T002）
- [X] T010 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中为 `FileItem` 新增计算属性（如 `displayTypeDescription: String`），`typeDescription` 为空字符串时返回 `"--"`，否则原样返回（依赖 T002）
- [X] T011 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增 `struct FileListHeaderView: View`，从 `@EnvironmentObject var columnLayout: ListColumnLayout` 读取宽度，渲染「名称/大小/修改时间/类型」四个表头标签，列间以竖直分隔线（短划线样式）分隔，宽度分别取 `columnLayout.nameWidth/sizeWidth/modifiedWidth/kindWidth`（本任务仅静态展示，暂不响应点击/拖动）（依赖 T007）
- [X] T012 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileTreeView.body` 中，将 `FileListHeaderView()` 插入到 `ScrollView` 上方（列表视图专属，网格视图渲染路径不受影响）（依赖 T011）
- [X] T013 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileTreeNode` 数据行渲染中，在现有名称列之后依次追加大小（`item.formattedSize`）、修改时间（`item.formattedModificationDate`）、类型（`item.displayTypeDescription`）三列，宽度分别对齐 `columnLayout.sizeWidth/modifiedWidth/kindWidth`；文本过长时复用现有 `.lineLimit(1)`/`.truncationMode` 截断方式（依赖 T008、T009、T010、T007）
- [X] T014 [US1] 确认 `macos/kepler/Kepler/Pages/MainPage.swift` 中目录行的「大小」列渲染始终显示为 `"--"`（`item.isDirectory == true` 时忽略 `formattedSize` 的其他分支结果），满足 FR-004（依赖 T013）
- [ ] T015 [US1] 按 `specs/006-list-header-columns/quickstart.md`「场景 A」手动验证：构建运行 Kepler，切换列表视图核对表头四列、列间分隔线、数据对齐、友好格式化数值、目录「大小」列为 `--`、空文件夹表头仍显示（依赖 T012、T013、T014）

**Checkpoint**: User Story 1（表头展示 MVP）应可独立运行与验证

---

## Phase 4: User Story 2 - 点击表头排序 (Priority: P2)

**Goal**: 点击表头列按该字段排序，再次点击切换升/降序；当前排序列标题加粗并显示方向箭头

**Independent Test**: 按 `quickstart.md`「场景 B — 点击表头排序」手动验证：依次点击四列表头核对排序结果、加粗+箭头样式、连续三次点击的方向循环、文件夹优先分组约定

### Implementation for User Story 2

- [X] T016 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileListHeaderView` 中为每个列标题添加点击手势：若点击列等于 `columnLayout.sortColumn` 则 `columnLayout.sortAscending.toggle()`，否则设置 `columnLayout.sortColumn = 该列` 且 `columnLayout.sortAscending = true`（对应 `data-model.md`「状态转换规则」，依赖 T011）
- [X] T017 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileListHeaderView` 中，为等于 `columnLayout.sortColumn` 的表头标题应用加粗字体，并在文字右侧显示方向箭头（升序 `chevron.up`/降序 `chevron.down` 或等价 SF Symbol）；非排序列保持常规字重且不显示箭头（依赖 T016）
- [X] T018 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileTreeView` 中新增计算属性 `sortedItems: [FileItem]`：对入参 `fileItems` 先按 `isDirectory` 分组（文件夹优先，与既有约定一致），组内再按 `columnLayout.sortColumn` 对应字段（名称用 `localizedCaseInsensitiveCompare`；大小/修改时间按数值/日期比较，`nil` 排在末尾；类型按 `localizedCaseInsensitiveCompare`）比较，并应用 `columnLayout.sortAscending` 方向；将 `body` 中 `ForEach(fileItems)` 改为 `ForEach(sortedItems)`（依赖 T007、T013）
- [X] T019 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileTreeNode.loadChildren()` 中，将现有硬编码的按名称排序替换为与 T018 相同的「目录优先分组 + `columnLayout` 排序字段/方向」比较逻辑，保持展开子文件夹时的排序与顶层列表一致（依赖 T007）
- [ ] T020 [US2] 按 `specs/006-list-header-columns/quickstart.md`「场景 B」手动验证：四列依次点击核对排序结果与加粗/箭头样式、连续三次点击验证升序→降序→升序循环、核对任意排序列下文件夹仍优先于文件（依赖 T016、T017、T018、T019）

**Checkpoint**: User Story 1 与 User Story 2 应均可独立运行与验证

---

## Phase 5: User Story 3 - 拖动调整列宽 (Priority: P3)

**Goal**: 拖动表头列间分隔线实时调整列宽，超出预设最小/最大宽度时停止

**Independent Test**: 按 `quickstart.md`「场景 C — 拖动调整列宽」手动验证：光标变化、拖动实时跟随、边界钳制、会话内列宽保持、重启后恢复默认

### Implementation for User Story 3

- [X] T021 [US3] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增 `struct ColumnResizeHandle: View`，参照既有 `SidebarResizeHandle` 的 `DragGesture(minimumDistance: 1, coordinateSpace: .global)` + `onHover` 切换 `NSCursor.resizeLeftRight` 实现，接受一个列宽 `Binding<CGFloat>` 及该列的最小/最大宽度参数，拖动时按 `min(max(newWidth, minWidth), maxWidth)` 钳制（依赖 T006）
- [X] T022 [US3] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `FileListHeaderView` 中，在「名称/大小」「大小/修改时间」「修改时间/类型」三处列间分隔线位置分别插入 `ColumnResizeHandle`，绑定 `columnLayout` 对应列宽与 T006 中定义的最小/最大宽度常量（依赖 T021、T011）
- [ ] T023 [US3] 按 `specs/006-list-header-columns/quickstart.md`「场景 C」手动验证：光标悬停变化、拖动实时跟随、达到最小/最大宽度后停止、切换视图/目录后列宽保持、（可选）重启应用后列宽恢复默认（依赖 T022）

**Checkpoint**: 三个用户故事均应可独立运行与验证

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: 跨故事的最终构建与范围自查

- [X] T024 运行 `cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`，确认全部改动后 `BUILD SUCCEEDED`，日志中无 `error:`/`No such module`（依赖 T001-T023 全部完成）
- [ ] T025 [P] 按 `specs/006-list-header-columns/quickstart.md`「场景 D — 边界与异常情形」手动验证：空文件夹、超长名称截断、窗口过窄时名称列自适应/横向滚动（依赖 T024）
- [X] T026 [P] 对照 `AGENTS.md` 2.3「精准手术式修改」自查本次 `macos/kepler/Kepler/Pages/MainPage.swift` 的 diff：确认改动仅限于本特性新增/必要修改的代码，未触及无关格式化、注释或既有网格视图逻辑（依赖 T024）

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**：无依赖，立即开始
- **Foundational (Phase 2)**：依赖 Setup 完成；**阻塞**全部用户故事
- **User Story 1 (Phase 3)**：依赖 Foundational 完成；不依赖 US2/US3
- **User Story 2 (Phase 4)**：依赖 Foundational 完成；`T018` 依赖 US1 的 `T013`（数据行需先具备大小/时间/类型列的渲染，排序才有意义可验证），其余任务不依赖 US1 的其他部分
- **User Story 3 (Phase 5)**：依赖 Foundational 完成（`T006` 提供的宽度状态）；不依赖 US1/US2 的排序逻辑，但 `T022` 需要 US1 的 `T011`（表头视图已存在）
- **Polish (Phase 6)**：依赖全部期望交付的用户故事完成

### 用户故事依赖说明

- **User Story 1 (P1)**：Foundational 完成后即可独立开始、独立验证（MVP）
- **User Story 2 (P2)**：需 Foundational 完成；`T018` 需等待 US1 的 `T013` 完成（数据行列渲染就绪），但表头点击交互（T016/T017）与 Foundational 完成后即可开始
- **User Story 3 (P3)**：需 Foundational 完成 + US1 的 `T011`（表头视图已存在，才有分隔线可插入拖动手柄）；不依赖 US2 的排序逻辑

### Within Each User Story

- 数据/状态基础（Foundational）→ 展示（US1）→ 交互增强（US2 排序 / US3 列宽），三者共享同一文件，按此顺序实现回归风险最低
- 每个故事完成后运行对应 quickstart 场景，确认独立可用后再进入下一故事

### Parallel Opportunities

- 由于全部实现任务集中在同一个 `MainPage.swift` 文件，**不建议**并行执行任何两个实现类任务（`T002`-`T023`）
- Polish 阶段的 `T025`（手动验证）与 `T026`（diff 自查）互不冲突，可标记 `[P]` 并行进行，但都需在 `T024` 构建通过之后

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. 完成 Phase 1: Setup（T001）
2. 完成 Phase 2: Foundational（T002-T007，关键阻塞项）
3. 完成 Phase 3: User Story 1（T008-T015）
4. **停下并验证**：按 quickstart 场景 A 独立测试表头展示
5. 视需要先行提交评审 / 演示（Finder 风格表头 MVP 已可见效果）

### Incremental Delivery

1. Setup + Foundational 完成 → 基础就绪
2. 加入 User Story 1 → 独立验证 → 表头展示 MVP
3. 加入 User Story 2 → 独立验证 → 支持点击排序
4. 加入 User Story 3 → 独立验证 → 支持拖动调整列宽
5. Polish 阶段收尾：全量构建 + 边界场景 + diff 范围自查

---

## Notes

- **T015/T020/T023/T025（quickstart 手动 GUI 验证）保持未勾选**：实现代理所在环境无法进行屏幕截图/可视化操作（`screencapture` 报 "could not create image from display"），因此无法亲眼确认表头渲染、点击排序、拖动列宽等交互效果。代码已完成、`xcodebuild build` 全部通过（T001/T024 均为 `BUILD SUCCEEDED`，无 `error:`），但这四项手动场景验证需要用户在本机 Xcode 中实际运行 Kepler.app 并按 `quickstart.md` 逐项核对后，再手动勾选。
- 本特性无独立团队并行分工场景（单文件、单人实现路径最合理），因此不提供「Parallel Example」代码块 —— 强行拆分并行反而增加同文件合并冲突风险
- `[Story]` 标签仅用于追溯任务与用户故事的对应关系，不代表可脱离顺序执行
- 每个 Phase 完成后建议提交一次代码变更，便于回滚与审查（对应宪章「精准手术式修改」「目标驱动与可验证交付」）
- 排序（US2）与列宽（US3）状态均为会话内内存状态，不涉及持久化改动，因此没有数据库迁移类任务
- 避免事项：不要在 Foundational 阶段之前编写任何用户故事的 UI 代码；不要在同一文件的多个任务上尝试真正并行编辑
