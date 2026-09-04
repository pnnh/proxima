# Implementation Plan: 取消沙盒模式并新增地址栏导航

**Branch**: `008-no-sandbox-address-bar`（当前 git 分支为 `main`，本特性未创建独立分支——`before_specify` 未注册建分支钩子，规格目录名与 git 分支名独立，符合 `/speckit-specify` 说明）

**Date**: 2026-09-04

**Spec**: [spec.md](./spec.md)

**Status**: ✅ Constitution Check 通过（2026-09-04 `/speckit-clarify` 已解决全部 3 项 BLOCKING 未决项），Phase 0/1 已执行；**2026-09-04 第二轮追加需求**（工具栏布局修复 + 收藏星标，见下方对应小节）Constitution Check 同样 PASSED，Phase 0/1 已增量更新

## Summary

主要需求：① 将 `macos/kepler` 应用从 App Sandbox 模式切换为无沙盒模式，且不再以 Mac App Store 分发为约束；② 将主窗口工具栏的静态目录标题替换为可编辑地址栏，展示"<位置>/子目录…"虚拟路径，支持在已收藏"位置"内跳转、支持绝对路径跳转到未收藏目录（含权限提示/错误反馈），支持 ESC 取消编辑。**第二轮追加**：③ 修复第一轮实现导致的工具栏布局问题——导航按钮组固定左侧、搜索/设置等工具组固定右侧、地址栏铺满两者之间的剩余空间并随窗口宽度自适应，同时为地址栏加上与展开态搜索框一致的白色背景；④ 虚拟路径跳转后同步侧边栏"位置"高亮、绝对路径跳转后清除侧边栏高亮；⑤ 地址栏非编辑态右侧新增收藏星标，用于从地址栏直接收藏/取消收藏当前浏览目录。

技术方案（第一轮）：沙盒切换落在 Xcode 工程构建配置与 `Kepler.entitlements`；地址栏落在 [MainPage.swift](../../macos/kepler/Kepler/Pages/MainPage.swift) 现有工具栏改造。**技术方案（第二轮，详见下方 Technical Context 与 [research.md](./research.md) §9–§13）**：将地址栏从 `.navigation` placement 移至 `.principal` placement（NSToolbar 语义下天然占据 leading/trailing 之间的弹性空间，直接解决"固定两侧+中间自适应"的布局需求，无需手写弹性宽度逻辑）；侧边栏高亮同步/清除直接复用既有 `selectedFolderID` 状态（`SidebarView` 行高亮已按 `folder.id == selectedFolderID` 派生，来源 [MainPage.swift:1403](../../macos/kepler/Kepler/Pages/MainPage.swift)）；收藏星标的添加/移除分别复用既有 `openFolder()` 书签创建模式与 `removeSavedFolder(_:)`。

## Technical Context

以下为客观事实，均可在现有仓库中核实，来源已标注（宪章原则 II：已存在取值可沿用并写明来源）：

**Language/Version**: Swift 6.0 — 来源：[project.pbxproj:484,548](../../macos/kepler/Kepler.xcodeproj/project.pbxproj) `SWIFT_VERSION = 6.0`

**Primary Dependencies**: SwiftUI + AppKit（工具栏、窗口）、SwiftData（`@Query`/`@Model` 持久化 `SavedFolder`）、Combine、本地包 ScintillaKit（`macos/kepler/packages/ScintillaKit`）、gRPC 客户端 `VulcanGRPCClient`（索引/搜索，间接依赖 GRPCNIOTransportHTTP2/GRPCCore/GRPCProtobuf）、外部框架 MTGravity（`SWIFT_INCLUDE_PATHS = "$(SRCROOT)/../../gravity/macos"`）——来源：[MainPage.swift:1-4](../../macos/kepler/Kepler/Pages/MainPage.swift)、[project.pbxproj](../../macos/kepler/Kepler.xcodeproj/project.pbxproj)

**Storage**: SwiftData（本地 SQLite）持久化 `SavedFolder`（displayName/path/bookmarkData/addedAt）——来源：[SavedFolder.swift](../../macos/kepler/Kepler/Models/SavedFolder.swift)

**Testing**: 未发现独立 XCTest target（`macos/kepler` 目录下无 `*Tests*` 目录/target）——现状记录，非本特性引入

**Target Platform**: macOS 26.0+（`MACOSX_DEPLOYMENT_TARGET = 26.0`）——来源：[project.pbxproj](../../macos/kepler/Kepler.xcodeproj/project.pbxproj)

**Project Type**: 单一 macOS 桌面应用（SwiftUI + AppKit 原生 App，非 web/mobile 多项目结构）

**Performance Goals**: 遵循 spec [SC-001](./spec.md)："已收藏位置下虚拟子路径跳转 3 秒内完成"；未见其他量化性能目标

**Constraints**:

- 无沙盒运行（spec FR-001/FR-002），不再以 App Store 分发为约束
- **关键既有事实**（影响 Phase 0 技术调研方向，非本阶段需澄清项）：当前 `project.pbxproj` 中 `CODE_SIGN_ENTITLEMENTS = ""`（Debug/Release 均为空字符串），仓库内搜索 `\.entitlements"` 在 pbxproj 中**零匹配**——即 `Kepler.entitlements` 与 `SwiftCDemo4.entitlements` 两个文件当前均未被 Kepler target 实际引用/签入构建产物；`Kepler.entitlements` 中声明的 `com.apple.security.app-sandbox = true` 目前是**死配置**（不影响实际构建的沙盒状态）。来源：`grep -n '\.entitlements"' macos/kepler/Kepler.xcodeproj/project.pbxproj`（零匹配）+ [project.pbxproj:431](../../macos/kepler/Kepler.xcodeproj/project.pbxproj)
- 另注意：`macos/kepler/Kepler.xcodeproj/project.pbxproj` 当前有未提交改动（`git status` 可见），新增了 `AUTOMATION_APPLE_EVENTS`、`ENABLE_RESOURCE_ACCESS_*`、`RUNTIME_EXCEPTION_*` 等 Hardened Runtime 细粒度键（推测为 Xcode 26 打开工程时自动写入，与本特性无因果关系），Phase 0 若需改动这批键须先与用户确认是否在本特性范围内（本计划不预先假定其归属）

**Scale/Scope**: 单机桌面应用；地址栏改动集中在 [MainPage.swift](../../macos/kepler/Kepler/Pages/MainPage.swift)（现有约 2046 行，工具栏定义于其 `.toolbar` modifier 内）一个核心视图文件；沙盒改动集中在 `Kepler.entitlements` 与 `project.pbxproj` 构建设置。**第二轮追加需求同样全部落在 `MainPage.swift` 内**（工具栏 placement 调整、`selectedFolderID` 赋值、星标视图与收藏/取消收藏逻辑）；`SidebarView`（同文件内定义，[MainPage.swift:1403](../../macos/kepler/Kepler/Pages/MainPage.swift) 起）的高亮渲染逻辑本身不需要改动，只读取已有的 `selectedFolderID` 参数——不新增文件、不改动 `SavedFolder.swift` 结构。

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

*对照 `.specify/memory/constitution.md` v2.0.0 原则 I–VI 逐条核对，并对 spec 中每一项用户未显式指定的事项执行《判定程序》(a)–(e)。*

### 原则 I–VI 合规性

| 原则 | 核对结果 |
| --- | --- |
| I. 显式需求是唯一授权范围 | ✅ 本 plan 仅围绕 spec.md 中 FR-001–FR-027（含第二轮修订/新增）展开，未引入未授权功能 |
| II. 未决策不得默认 | ✅ 此前 3 项 BLOCKING 未决项已经 2026-09-04 `/speckit-clarify` 会话由用户以明确决策解决（见 spec.md `## Clarifications`），并落实为 FR-010、FR-019、FR-020；本阶段新发现的 1 项低影响事项已按原则 IV 记录为内部细节（见下方判定程序结果） |
| III. 推荐不是批准 | ✅ 本 plan 未替用户做产品决策；Phase 0 研究中新发现的既有功能交互影响已如实记录并按内部细节标准判定，未擅自当作用户已批准的需求变更 |
| IV. 内部细节低摩擦 | ✅ 已将纯内部技术选型（见 Technical Context 来源标注）及 Phase 0 新发现的 1 项低影响事项单行记录，未逐条提问 |
| V. 最小必要修改与实施边界 | ✅（暂定）Project Structure 仅涉及 spec 明确指向的文件；范围将在 Phase 1/tasks 阶段随 Boundary Report 收紧 |
| VI. 预授权质量基线 | N/A（本阶段未产出实现代码） |

### 判定程序 (a)–(e) 逐项结果

**此前 3 项 BLOCKING 已于 2026-09-04 `/speckit-clarify` 解决**（详见 spec.md `## Clarifications` / `### Session 2026-09-04`）：

1. 位置显示名称匹配策略 → 已决策为**大小写敏感精确匹配；重名按"位置"列表当前顺序取第一个匹配项** → 落实为 [FR-010](./spec.md#functional-requirements)。
2. 虚拟路径中 `.`/`..` 的处理边界 → 已决策为**一律禁止，出现即拒绝输入并在内容区域报错** → 落实为 [FR-019](./spec.md#functional-requirements)（同时简化了 FR-012，移除了不再需要的"根目录范围之外"判定逻辑）。
3. 地址栏编辑中途遭遇外部目录/位置变化 → 已决策为**强制丢弃草稿并同步新目录** → 落实为 [FR-020](./spec.md#functional-requirements)。

**Phase 0 研究中新发现的 1 项事项（判定为内部细节，非 BLOCKING）**：

- **移除 `.principal` 标题对既有「点击空白处退出搜索」手势的影响**（来源：[research.md §1](./research.md)）——FR-003 要求移除居中标题，而该标题 `Text` 上原挂载着 007 特性引入的"关键词为空时点击标题空白处退出搜索"手势（`onTapGesture` + `exitSearch()`，来源：[MainPage.swift:468-476](../../macos/kepler/Kepler/Pages/MainPage.swift)，对应 007 spec 的 FR-024）。移除该 `Text` 后此手势失去载体。判定程序：(a) 命中（确实改变可观察行为——少了一条退出路径）；但该能力存在**两条不受本特性影响、依然完整可用的冗余退出路径**（搜索框内放大镜图标 `onTapGesture { exitSearch() }`，来源 [MainPage.swift:261](../../macos/kepler/Kepler/Pages/MainPage.swift)；以及 [research.md §10](../007-vulcan-index-search/research.md) 记录的双路径 ESC 快捷键），用户退出空关键词搜索状态的**能力未减少**，仅减少一条非必要冗余路径，不改变功能可用性下限，故按原则 IV 判定为内部细节：**不新增替代手势，任其自然消失，退出搜索仍完全可行**，单行记录，不视为对 007 既有行为的实质性破坏。

### 门禁结论

**PASSED** —— 3 项此前的 BLOCKING 未决项均已通过 `/speckit-clarify` 解决且落实为正式 FR；Phase 0 研究新发现的 1 项事项经判定程序确认为低影响内部细节，无新增 BLOCKING 项。可以继续 Phase 0/1。

### Post-Design Re-check（Phase 1 完成后复核）

Phase 1 产出（[data-model.md](./data-model.md)、[contracts/address-bar-input-contract.md](./contracts/address-bar-input-contract.md)、[quickstart.md](./quickstart.md)）未引入任何新的持久化实体/schema 变更、未新增外部依赖、未涉及新的安全/隐私/权限模型（FR-013 的系统授权提示复用 macOS TCC 内建机制，见 [research.md §7](./research.md#7-无权限绝对路径的系统授权提示触发方式)，非本特性自建）。判定程序 (a)–(e) 复核结果与 Phase 0 前一致，**PASSED**，无需追加 Complexity Tracking 条目。

### 2026-09-04 第二轮追加需求 Constitution Check

*针对 spec.md 第二轮澄清新增/修订的 FR-004（修订）、FR-021–FR-027 与 User Story 6 执行同样的判定程序。*

**用户已在 `/speckit-clarify` 阶段以编号选项明确决策、无需本阶段判定的事项**：

1. 收藏星标可用条件（"有效"定义）→ 已决策为"任意可浏览目录（`currentDirectory` 非空且可访问），不限于已收藏位置范围内" → 落实为 [FR-023](./spec.md#functional-requirements)。
2. 收藏星标点击语义 → 已决策为"可切换收藏/取消收藏，等同侧边栏现有添加/移除操作" → 落实为 [FR-025](./spec.md#functional-requirements)。

**本阶段（Phase 0 研究）新发现、经判定程序确认为内部技术细节（原则 IV，非 BLOCKING）的事项**：

- **地址栏"铺满剩余空间"的具体实现机制**——spec FR-004 只描述外部可观察效果（导航组固定左、工具组固定右、地址栏自适应中间），未指定技术手段；判定程序：(a)(b)(c)(d)(e) 全部为否（不改变任何外部行为——效果已由 FR-004 明确定义，这里只是"如何达成"的技术选型）。[research.md §9](./research.md#9-地址栏铺满剩余空间的实现机制fr-004-修订) 确认 SwiftUI `.toolbar` 在 macOS 上把 `.principal` placement 映射为 NSToolbar 的弹性空间区域，直接采用该 placement 而非手写宽度计算，属纯内部实现细节，单行记录。
- **收藏星标"添加位置"时书签创建方式的选择**——沿用 [MainPage.swift](../../macos/kepler/Kepler/Pages/MainPage.swift) 既有 `openFolder()` 的 `url.bookmarkData(options: .withSecurityScope, ...)` 模式（原则 II：已存在同类实现可沿用），而非因应用已无沙盒而改用更简化的书签创建方式；判定：不改变外部行为（`SavedFolder.bookmarkData` 字段语义、数据结构均不变），属内部技术细节。
- **"有效"的可访问性判定**——鉴于 `currentDirectory` 只有在已成功列出目录内容后才会被设置（`loadFiles(from:)` 已完成），"存在有效的当前浏览目录"等价于 `currentDirectory != nil`，无需额外的运行时可访问性探测；判定：不改变外部行为（用户决策已限定"任意可浏览目录"，此处仅是该决策在代码层面的等价判定方式），内部细节。

**门禁结论**：**PASSED**——两项用户已决策事项已落实为 FR，三项新发现的技术选型经判定程序确认均为内部细节，无新增 BLOCKING 项，可继续 Phase 0/1 增量更新。

## Project Structure

### Documentation (this feature)

```text
specs/008-no-sandbox-address-bar/
├── plan.md                                        # 本文件
├── research.md                                    # Phase 0 输出（已生成）
├── data-model.md                                  # Phase 1 输出（已生成）
├── quickstart.md                                  # Phase 1 输出（已生成）
├── contracts/
│   └── address-bar-input-contract.md              # Phase 1 输出（已生成）
└── tasks.md                                       # 第一轮 20/25 已完成（/speckit-implement）；第二轮增量任务待 /speckit-tasks 重新生成
```

### Source Code（涉及范围，来源已在 Technical Context 标注；最终范围以 Phase 1/tasks 阶段 Boundary Report 为准）

```text
macos/kepler/
├── Kepler/
│   ├── Kepler.entitlements          # 沙盒声明（FR-001/FR-002）
│   ├── Pages/MainPage.swift         # 工具栏地址栏改造（FR-003–FR-020、FR-004 修订、FR-021–FR-027）
│   └── Models/SavedFolder.swift     # 虚拟路径起点"位置"数据来源（只读引用，预计不改结构）
└── Kepler.xcodeproj/project.pbxproj # CODE_SIGN_ENTITLEMENTS 等构建配置（FR-001/FR-002）
```

**Structure Decision**：单一 macOS 原生应用工程（无独立 backend/frontend 或多模块拆分需求）；改动集中在上表列出的既有文件，不新增顶层目录。此结构判断为内部技术细节（不改变外部行为/契约），按原则 IV 自主决定并记录，未纳入判定程序阻塞项。

## Complexity Tracking

不适用——Constitution Check 中的 FAILED 项属"未决产品决策"，不属于"需要为额外复杂度做辩护"的场景，无需填写本表。
