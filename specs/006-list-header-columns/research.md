# Research: 列表视图 Finder 风格表头

**Feature**: [spec.md](./spec.md) | **Plan**: [plan.md](./plan.md)

本特性的 Technical Context 中没有遗留 `NEEDS CLARIFICATION` 项；以下记录关键技术决策及理由，供实现阶段（`/speckit.tasks` → `/speckit.implement`）直接引用，避免在编码时重新调研。

## 1. 文件大小友好格式化

- **Decision**: 使用 `Foundation.ByteCountFormatter`（`countStyle = .file`）将字节数转换为 B/KB/MB/GB 等单位。
- **Rationale**: 系统内置 API，行为与 Finder「大小」列一致，自动处理单位换算与本地化数字格式，零第三方依赖，符合宪章「简洁优先」原则。
- **Alternatives considered**:
  - 手写字节数换算函数（`/ 1024` 逐级判断）——重复造轮子，且容易在舍入、单位缩写本地化上与系统行为不一致，予以否决。

## 2. 修改时间格式化

- **Decision**: 使用 `Foundation.DateFormatter`，`dateStyle = .medium`、`timeStyle = .short`，跟随系统当前 `Locale`/`TimeZone`。
- **Rationale**: spec.md 仅要求「本地化、易读的日期时间格式」，未强制要求逐字复刻 Finder 的相对日期算法（今天/昨天等）；`DateFormatter` 的 `.medium/.short` 组合已能满足「本地化 + 易读」且实现成本最低。
- **Alternatives considered**:
  - `RelativeDateTimeFormatter` 搭配自定义「今天/昨天」分支逻辑，更贴近 Finder 视觉效果，但引入额外的日期边界判断复杂度；spec.md 的 Assumptions 未将其列为强制要求，按「简洁优先」暂不采用，如后续用户反馈需要可在独立特性中升级。

## 3. 文件「类型」列文案来源

- **Decision**: 使用 `URL.resourceValues(forKeys:)` 中的 `.localizedTypeDescriptionKey`（`URLResourceValues.localizedTypeDescription`）获取系统本地化类型描述（如「文件夹」「PDF 文档」），与文件大小（`.fileSizeKey`）、修改时间（`.contentModificationDateKey`）在**同一次** `resourceValues(forKeys:)` 调用中批量读取。
- **Rationale**: 这正是 Finder「种类」列所使用的同一套 Launch Services 元数据，无需额外解析扩展名或引入映射表即可与 Finder 表现一致；与现有 `loadFiles(from:)`/`loadChildren()` 中已使用的 `.isDirectoryKey` 属于同一 API 家族，可以合并为一次 `resourceValues` 调用，避免每个文件多次系统调用（性能与代码简洁双重收益）。
- **Alternatives considered**:
  - 基于文件扩展名自建映射表（如 `.pdf → "PDF 文档"`）——需要覆盖大量扩展名且与系统本地化脱节（英文系统下应显示英文类型名），维护成本高，予以否决。
  - 复用现有 `FileTypeDetectionService`（当前用于选择 Scintilla 语法高亮 lexer）——其输出是"编程语言语法类别"（如 `.swift`、`.json`），语义与 Finder「种类」列不同（不区分文件夹、不覆盖图片/压缩包等非文本类型），不适合直接复用。

## 4. 列宽拖动手势

- **Decision**: 复用现有 `SidebarResizeHandle`（`MainPage.swift` 内）使用的 `DragGesture(minimumDistance: 1, coordinateSpace: .global)` + `onHover` 切换 `NSCursor.resizeLeftRight` 的实现模式，为每一列分隔线单独实例化一个同构的拖动手柄视图，绑定对应列的宽度状态与该列的最小/最大宽度常量。
- **Rationale**: 项目中已有且经过验证的横向拖动交互模式（用于侧边栏宽度调整），直接复用可保证手感一致、无需重新设计手势识别逻辑,符合「严格匹配现有代码风格」与「简洁优先」。
- **Alternatives considered**:
  - 使用 `NSSplitView`/`NSTableView`（AppKit 原生表格，自带列宽拖动与表头排序）——功能更完整，但需要通过 `NSViewRepresentable` 桥接，改动面远大于在现有 SwiftUI 树中增量添加表头视图，且与 `FileTreeView` 现有的 SwiftUI `LazyVStack` 递归渲染方式（用于文件夹展开子节点）耦合复杂，不符合「精准手术式修改」，予以否决。

## 5. 列宽与排序状态的跨行共享方式

- **Decision**: 新增一个 `final class ListColumnLayout: ObservableObject`，持有四列宽度（`@Published var nameWidth/sizeWidth/modifiedWidth/kindWidth: CGFloat`）与排序状态（`@Published var sortColumn: ColumnKey`、`@Published var sortAscending: Bool`），在 `FileTreeView` 层级创建并通过 `.environmentObject(...)` 注入，供 `FileListHeaderView`（表头）与递归的 `FileTreeNode`（数据行）共同读取。
- **Rationale**: `FileTreeNode` 是递归组件，当前初始化器已携带 7 个闭包参数；若为列宽/排序状态逐层新增 `Binding` 参数，每一层递归调用都要改写，属于大范围改动，违反「精准手术式修改」。使用 `EnvironmentObject` 只需在 `FileTreeView` 顶层注入一次，`FileTreeNode` 内部按需读取，改动面局限在「新增读取代码」而非「修改所有调用签名」。
- **Alternatives considered**:
  - 逐层传递 `Binding<CGFloat>` ×4 + 排序状态 ×2 —— 改动面大，且每新增一层递归都要重复搬运，长期维护成本高，予以否决。
  - 全局单例（如 `ListColumnLayout.shared`）—— 不符合 SwiftUI 数据流最佳实践，且如果未来同一进程内出现多个独立的列表视图实例（例如新窗口/分屏），全局单例会导致状态互相污染，予以否决。

## 6. 排序逻辑与既有「文件夹优先」约定的整合

- **Decision**: 保留 `loadFiles(from:)` 现有比较器中的 `if a.isDirectory != b.isDirectory { return a.isDirectory }` 分组前置逻辑不变，仅将「组内比较」部分从「固定按名称比较」改为「按 `sortColumn` 对应字段比较」（名称沿用 `localizedCaseInsensitiveCompare`，大小/修改时间做数值/日期比较，类型按 `localizedTypeDescription` 字符串比较），`sortAscending` 继续控制升/降序方向。
- **Rationale**: 与 spec.md FR-015、Assumptions 中「排序时文件夹与文件的分组行为沿用现有约定并扩展到其他列」的要求直接对应；对既有比较器的修改被限制在「组内比较键」这一处，属于最小必要改动。
- **Alternatives considered**:
  - 取消文件夹优先分组，改为纯按所选字段全局排序（更接近 Finder 默认行为）——与 spec.md 明确记录的 Assumption 冲突（该假设是为了不破坏现有用户习惯而做出的选择），不采用。

## 7. 自动化测试现状

- **Decision**: 不新增 XCTest Target；本特性的验证方式为按照 `quickstart.md` 手动运行 Kepler.app 并逐条核对 spec.md 的验收场景，构建成功（`xcodebuild build`）作为最低门禁。
- **Rationale**: 依据宪章原则 II「源码为真相」，已确认 `Kepler.xcodeproj/project.pbxproj` 中当前仅有一个 `com.apple.product-type.application` Target，没有任何测试 Target 或测试源文件；为一个 UI 交互特性引入全新测试基础设施（Target 配置、CI 接入等）超出本次需求范围，且宪章原则 III「简洁优先」要求不引入未被请求的基础设施。
- **Alternatives considered**:
  - 新增 XCTest UI 测试 Target —— 改动面从「一个 Swift 文件」扩大到「工程配置 + 新 Target + CI」，且用户需求本身未提出测试基础设施诉求，予以否决（如后续用户明确要求，应作为独立特性处理）。
