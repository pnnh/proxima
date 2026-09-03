# Implementation Plan: 列表视图 Finder 风格表头

**Branch**: `006-list-header-columns` | **Date**: 2026-09-03 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/006-list-header-columns/spec.md`

**Note**: This template is filled in by the `/speckit.plan` command. See `.specify/templates/plan-template.md` for the execution workflow.

## Summary

在 macOS Kepler 应用主页面（`Kepler/Pages/MainPage.swift`）的列表视图中，为文件列表新增一个 Finder 风格的表头行，展示「名称」「大小」「修改时间」「类型」四列；列之间以竖直分隔线分隔，用户可拖动分隔线在预设的最小/最大宽度范围内调整列宽，可点击列标题在升序/降序之间切换排序，当前排序列的标题加粗并显示方向箭头。技术方案：复用 `URLResourceValues` 一次性读取文件大小/修改时间/系统本地化类型描述，用 `ByteCountFormatter`/`DateFormatter` 做友好格式化，并引入一个 `ObservableObject` 承载列宽与排序状态，通过 `EnvironmentObject` 注入表头与递归的文件树行视图，避免逐层修改现有 `FileTreeNode` 的多参数初始化器。

## Technical Context

**Language/Version**: Swift 6.0（`SWIFT_VERSION = 6.0`，Xcode 工程 `macos/kepler/Kepler.xcodeproj`）

**Primary Dependencies**: SwiftUI + AppKit（macOS 原生 UI）；`Foundation`（`ByteCountFormatter`、`DateFormatter`、`URLResourceValues`）；无需新增第三方依赖

**Storage**: 本特性状态（列宽、排序列、排序方向）为内存中的 SwiftUI `@State`/`ObservableObject`，不落盘持久化（见 spec.md「Assumptions」）；不涉及 SwiftData/数据库改动

**Testing**: 该 Xcode 工程当前未配置任何 XCTest Target（`project.pbxproj` 中仅有 `Kepler` 一个 `com.apple.product-type.application` Target），无既有自动化测试可复用；本特性通过 `quickstart.md` 中的手动运行验证场景交付，构建通过（`xcodebuild build`）作为最低门禁

**Target Platform**: macOS 26.0+（`MACOSX_DEPLOYMENT_TARGET = 26.0`），Kepler.app 桌面应用

**Project Type**: 桌面应用（单一 Xcode App Target，非前后端分离）

**Performance Goals**: 与 spec.md SC-003/SC-004 对齐 —— 100 个文件/文件夹的目录切换排序后 1 秒内完成重新渲染；拖动列宽过程中随鼠标位置实时跟随，无可感知卡顿

**Constraints**: 仅修改「列表视图」渲染与交互，不影响「网格视图」现有行为；列宽调整需符合预设最小/最大边界（具体像素值在 `data-model.md` 中给出，参考 Finder 典型取值）；不引入新的持久化存储

**Scale/Scope**: 单个 Swift 源文件（`Kepler/Pages/MainPage.swift`，现约 1535 行）内的新增/修改；影响的既有结构：`FileItem`、`PSMainPage`（`sortAscending` 状态与工具栏排序按钮）、`ContentAreaView`、`FileTreeView`、`FileTreeNode`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

*Language (宪章原则 I)：本 plan 及同特性 research/data-model/quickstart/contracts 的说明性文字 MUST 使用简体中文；API/路径/库名等标识符可保留英文。*

对照 `.specify/memory/constitution.md` 原则 I–V：

| 原则 | 检查结果 |
| --- | --- |
| I. 简体中文优先 | ✅ 本计划及配套产物（research.md、data-model.md、quickstart.md）全部使用简体中文撰写，技术标识符保留英文 |
| II. 源码为真相 | ✅ 已直接阅读 `MainPage.swift`、`Kepler.xcodeproj/project.pbxproj`、`FileTypeDetectionService.swift` 等源码确认现状（无表头、无大小/修改时间/类型字段、无测试 Target），方案基于实际代码而非文档假设 |
| III. 简洁优先 | ✅ 复用系统 API（`ByteCountFormatter`/`DateFormatter`/`URLResourceValues.localizedTypeDescriptionKey`）完成友好格式化与类型描述，不自造格式化逻辑或引入第三方库；列宽拖动手势复用既有 `SidebarResizeHandle` 的 `DragGesture` 模式 |
| IV. 精准手术式修改 | ✅ 新增内容以「追加新结构体/状态」为主，仅对 `FileItem`、`loadFiles`/`loadChildren`、`sortAscending` 相关排序比较逻辑做最小必要修改；引入 `ObservableObject` 承载列宽/排序状态以避免逐层改写 `FileTreeNode` 递归调用的参数列表 |
| V. 目标驱动与可验证交付 | ✅ `quickstart.md` 提供可执行的手动验证场景，对应 spec.md 的验收场景与成功标准；无自动化测试门禁的工程现状已如实记录，而非假装存在测试 |

无违反项，**Complexity Tracking 留空**。

## Project Structure

### Documentation (this feature)

```text
specs/006-list-header-columns/
├── plan.md              # 本文件（/speckit.plan 输出）
├── research.md          # Phase 0 输出
├── data-model.md         # Phase 1 输出
├── quickstart.md         # Phase 1 输出
└── tasks.md              # Phase 2 输出（由 /speckit.tasks 生成，本命令不创建）
```

未生成 `contracts/`：本特性是纯内部 macOS 应用 UI 交互（列表表头/排序/列宽），不对外暴露 API、CLI 或其他系统间契约，依据 Outline 中「Skip if project is purely internal」的规则跳过。

### Source Code (repository root)

本仓库为多平台单体仓库（`macos/`、`ios/`、`linux/`、`android/`、`web/`、`quark/`、`gravity/`、`services/` 等并列），本特性仅涉及 macOS 应用内的一个既有页面文件，采用如下结构：

```text
macos/kepler/
├── Kepler.xcodeproj/
│   └── project.pbxproj          # 现有工程文件，本特性不新增/删除源文件条目
└── Kepler/
    └── Pages/
        └── MainPage.swift        # 本特性的全部改动集中于此文件（新增结构体 + 修改现有结构体/函数）
```

**Structure Decision**: 沿用 `MainPage.swift` 现有的「页面级子视图全部同文件内定义」惯例（`SidebarView`、`ContentAreaView`、`FileItemView`、`FileTreeView`、`FileTreeNode`、`StatusBarView` 均已定义于此文件），新增的 `ColumnKey` 枚举、`ListColumnLayout` 状态对象、`FileListHeaderView` 表头视图、列宽拖动手柄视图继续追加到同一文件中，不新建 Swift 文件、不修改 `project.pbxproj`，符合宪章「精准手术式修改」与「严格匹配现有代码风格」的要求。

## Complexity Tracking

*无 Constitution Check 违规项，本节留空。*
