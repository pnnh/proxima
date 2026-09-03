# Implementation Plan: 位置目录索引与关键词搜索（vulcan 集成）

**Branch**: `007-vulcan-index-search` | **Date**: 2026-09-03（增量更新：2026-09-04） | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/007-vulcan-index-search/spec.md`

**Note**: This template is filled in by the `/speckit.plan` command. See `.specify/templates/plan-template.md` for the execution workflow.

## Summary

为 vulcan（`services/vulcan`，C++ gRPC 服务）新增目录索引与关键词搜索能力：新增 `UpdateIndex`/`Search` 两个 RPC，索引数据以 sqlite 写入位置目录下的 `.vulcan/` 隐藏目录；Kepler（macOS）新增 `VulcanGRPCClient`，在工具栏新增可展开的搜索框、在侧边栏「位置」条目新增右键菜单（移除位置/刷新索引 + 加载指示），并复用 [[006-list-header-columns]] 已实现的 `FileItem`/`ContentAreaView` 展示与排序管线渲染搜索结果，不重新设计展示组件。技术方案基于对源码的实地核实：Swift 侧 gRPC 桩代码在本仓库是**手写**的最小 protobuf 编解码实现（并非真正跑通 `protoc-gen-swift`/`protoc-gen-grpc-swift`，这两个插件在开发机上未安装），本特性沿用这一既有约定手写 `vulcan.pb.swift`/`vulcan.grpc.swift`，而不是假设 `make proto-gen` 能直接产出可用代码。

## Technical Context

**Language/Version**: C++23（vulcan 服务端，`CMAKE_CXX_STANDARD 23`）；Swift 6.0（Kepler 客户端，`SWIFT_VERSION = 6.0`）

**Primary Dependencies**:

- vulcan（C++）：`gRPC`/`protobuf`（既有）、`unofficial-sqlite3`（新增引入，仓库根 `vcpkg.json` 已声明该 vcpkg 包，`gravity` 模块已有先例 `find_package(unofficial-sqlite3 CONFIG REQUIRED)` + `unofficial::sqlite3::sqlite3`）、`spdlog`（既有）
- Kepler（Swift）：`GRPCCore`/`GRPCNIOTransportHTTP2`/`GRPCProtobuf`/`SwiftProtobuf`（既有 SPM 依赖，`MagneticGRPCClient.swift` 已验证的用法）、SwiftUI/AppKit（既有）

**Storage**: 每个「位置」目录下新增 `.vulcan/index.sqlite`（vulcan 侧读写，单表 `files`，见 `data-model.md`）；Kepler 侧不新增本地持久化（搜索状态为内存 `@State`，与 [[006-list-header-columns]] 的列宽/排序状态一致的会话级生命周期）

**Testing**: vulcan 与 Kepler 均无既有自动化测试基础设施（`services/vulcan` 无测试目录；`Kepler.xcodeproj` 无 XCTest Target，已在 [[006-list-header-columns]] 的 `research.md` 中确认过一次，本特性延续同一现状）；验证方式为 `quickstart.md` 手动场景 + 两端各自的构建通过（`cmake --build` / `xcodebuild build`）

**Target Platform**: vulcan 服务端需保持跨平台可构建（macOS/Linux/Windows，与其现有 `ConvertWebP`/`ConvertSvg` 的跨平台约束一致，新增索引/搜索代码只能使用 `std::filesystem` 等标准库，不得引入 macOS-only API）；Kepler 客户端为 macOS 26.0+ 沙盒应用

**Project Type**: 跨进程双组件特性（C++ gRPC 服务端新增接口 + macOS SwiftUI 客户端新增 UI/网络层），非单一项目结构

**Performance Goals**: 与 spec.md SC-001/SC-003 对齐——典型规模目录（数千文件量级）索引可在数十秒内完成且不阻塞浏览；搜索请求在索引就绪后应在感知上「很快」返回（本地 sqlite 查询，无网络往返之外的显著延迟）

**Constraints**:

- Kepler 是沙盒应用，vulcan 作为独立进程访问用户「位置」目录依赖用户手动为 `vulcan_server` 授予「完全磁盘访问权限」（spec.md FR-001，已澄清，不在本特性内提供引导流程）
- 搜索结果硬上限 200 条（vulcan 侧可配置常量），排序仅在 Kepler 本地对已取回结果重排，不因排序产生新请求（FR-014）
- 索引/搜索仅作用于「位置」目录整体，子目录参数只用于搜索阶段过滤（FR-004）
- 「移除位置」不清理 `.vulcan` 索引数据，不新增删除索引接口（FR-019，已澄清）

**Scale/Scope**:

- `services/vulcan/protocol/vulcan.proto`：新增 `IndexRequest`/`IndexResponse`/`SearchRequest`/`SearchResultItem`/`SearchResponse`/`ErrorCode` 消息与 `UpdateIndex`/`Search` 两个 RPC
- `services/vulcan/indexer/`（新目录）：索引建立/更新与搜索查询的 C++ 实现
- `services/vulcan/server/service_impl.{h,cpp}`：新增两个 RPC 方法实现，委托给 `indexer/`
- `services/vulcan/CMakeLists.txt`：新增 `unofficial-sqlite3` 依赖与 `vulcan_indexer` 静态库目标
- `macos/kepler/Kepler/Generated/vulcan.pb.swift`、`vulcan.grpc.swift`（新增，手写风格同 `service.pb.swift`/`service.grpc.swift`）
- `macos/kepler/Kepler/Services/VulcanGRPCClient.swift`（新增，结构对齐 `MagneticGRPCClient.swift`）
- `macos/kepler/Kepler/Pages/MainPage.swift`：工具栏搜索入口、`SidebarFolderRow` 右键菜单+加载指示、`PSMainPage` 搜索状态与内容区错误/边界提示、搜索结果转换为既有 `FileItem` 复用 `ContentAreaView`；**增量（2026-09-04）**：搜索展开时不再隐藏其它工具栏按钮、修复 ESC 退出可靠性、clear 图标点击需一并收起搜索框、新增点击标题栏空白区域退出（见下方「Increment」一节与 `research.md` 新增决策）
- `macos/kepler/Makefile`：新增 `proto-gen-vulcan` 说明性目标（文档记录手写桩代码来源，而非真正可执行的 codegen 命令，见 `research.md`）

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

*Language (宪章原则 I)：本 plan 及同特性 research/data-model/quickstart/contracts 的说明性文字 MUST 使用简体中文；API/路径/库名等标识符可保留英文。*

对照 `.specify/memory/constitution.md` 原则 I–V：

| 原则 | 检查结果 |
| --- | --- |
| I. 简体中文优先 | ✅ 本计划及配套产物全部使用简体中文撰写，技术标识符保留英文 |
| II. 源码为真相 | ✅ 已实地核实 `services/vulcan/*`、`services/magnetic/*`、`MagneticGRPCClient.swift`、`Kepler/Generated/*`、`Kepler.entitlements`、`Kepler.xcodeproj/project.pbxproj`、`vcpkg.json`、`quark` 的 sqlite 封装等源码；发现 Swift 侧「生成」代码实为手写而非真正跑通 protoc 插件这一关键事实，并据此调整了技术方案，而非照抄 Makefile 注释的表面说法 |
| III. 简洁优先 | ✅ 复用既有 `MagneticGRPCClient`/生成代码手写模式、复用 `unofficial-sqlite3`（已在 `gravity` 中验证）而非引入新的 ORM/查询库、复用 Feature 006 的 `FileItem`/`ContentAreaView` 渲染管线展示搜索结果，不新造一套展示组件；`UpdateIndex` 采用「阻塞至完成的 unary RPC」而非引入额外的进度流式接口，因为浏览本身已经是异步非阻塞的，不需要更复杂的机制 |
| IV. 精准手术式修改 | ✅ vulcan 侧新增能力放入新目录 `indexer/`，不改动既有 `converter/` 转换逻辑；`vulcan.proto` 只追加新消息与 RPC，不改动既有 `ConvertRequest`/`ConvertResponse`；Kepler 侧新增 `VulcanGRPCClient.swift` 独立文件，`MainPage.swift` 的改动限定在工具栏、`SidebarFolderRow`、`PSMainPage` 状态与内容区提示，不触碰既有 `ContentAreaView`/`FileTreeView`/`FileTreeNode` 组件实现（仅传入不同的 `fileItems` 数据源） |
| V. 目标驱动与可验证交付 | ✅ `quickstart.md` 提供覆盖 spec.md 全部 6 个用户故事的手动验证场景，明确记录两端均无自动化测试的现状，不假装存在测试 |

无违反项，**Complexity Tracking 留空**。

## Project Structure

### Documentation (this feature)

```text
specs/007-vulcan-index-search/
├── plan.md              # 本文件
├── research.md          # Phase 0 输出
├── data-model.md         # Phase 1 输出
├── quickstart.md         # Phase 1 输出
├── contracts/
│   └── vulcan.proto      # Phase 1 输出：新增/扩展后的完整 vulcan gRPC 契约
└── tasks.md              # Phase 2 输出（由 /speckit.tasks 生成，本命令不创建）
```

### Source Code (repository root)

```text
services/vulcan/
├── protocol/
│   └── vulcan.proto              # 扩展：新增索引/搜索消息与 RPC
├── indexer/                       # 新增目录
│   ├── index_service.h/.cpp       # 遍历位置目录 + 写入 .vulcan/index.sqlite
│   └── search_service.h/.cpp      # 基于 sqlite 的关键词查询
├── server/
│   ├── service_impl.h/.cpp        # 扩展：新增 UpdateIndex/Search 方法，委托给 indexer/
│   └── main.cpp                   # 不变
├── converter/                     # 不变（既有图片转换逻辑）
└── CMakeLists.txt                 # 扩展：新增 unofficial-sqlite3 依赖 + vulcan_indexer 目标

macos/kepler/
├── Makefile                       # 扩展：新增 proto-gen-vulcan 说明性目标
└── Kepler/
    ├── Generated/
    │   ├── vulcan.pb.swift         # 新增：手写消息结构体（同 service.pb.swift 风格）
    │   └── vulcan.grpc.swift       # 新增：手写服务描述符+客户端协议（同 service.grpc.swift 风格）
    ├── Services/
    │   └── VulcanGRPCClient.swift  # 新增：对齐 MagneticGRPCClient.swift 结构
    └── Pages/
        └── MainPage.swift          # 扩展：搜索工具栏入口、位置右键菜单、搜索状态与结果展示
```

**Structure Decision**: vulcan 侧新增能力放在与 `converter/` 平级的新目录 `indexer/`，保持既有「按功能域分目录、`server/` 只做 RPC 转发」的结构；Kepler 侧沿用「一个远端服务对应一个 `XxxGRPCClient.swift`」的既有约定（`MagneticGRPCClient.swift` 先例），`MainPage.swift` 继续沿用「页面级子视图同文件内定义」的既有惯例（Feature 006 已确认并延续），不新增页面级 Swift 文件。

## Increment: 搜索工具栏布局与取消交互修复（2026-09-04）

**背景**：spec.md 2026-09-04 澄清会话补充了 3 项此前遗漏的行为（FR-005 措辞更新、新增 FR-022~FR-024）。本特性主体已实现并通过构建验证（见 `tasks.md`），本次是针对这几点差异的小范围修复，不改变整体架构、不涉及 vulcan（C++）侧或 gRPC 契约。

**现状核实**：源码显示 `searchFieldView` 已经尝试了 `.onExitCommand`（Esc）和一个清除按钮，但均存在缺口——`.onExitCommand` 在 SwiftUI 工具栏内的 `TextField` 场景下不保证可靠接收 Esc（工具栏项的响应者链与主内容视图不完全一致，是 SwiftUI/AppKit 混合场景下的已知薄弱点）；清除按钮目前只清空关键词、未收起 `isSearchFieldExpanded`；搜索展开时其余按钮被整体隐藏（`if isSearchFieldExpanded { searchFieldView } else { <全部按钮> }` 的二选一结构）；点击标题栏空白区域退出的交互此前完全未实现。

**修复方案**：

1. **不再隐藏其它按钮**：把 `if/else` 二选一结构改为并列——搜索展开时 `searchFieldView` 与其余按钮（新建文件夹/新建文件/排序/隐藏文件/网格列表切换）同时渲染在同一个 `ToolbarItemGroup` 内。不引入 AppKit `NSSearchToolbarItem` 桥接（已在 2026-09-04 澄清中确认），窗口过窄时依赖 macOS 原生工具栏溢出（"»"）菜单，零额外代码。
2. **ESC 可靠退出**：在 `searchFieldView` 中新增一个不可见的 `Button`（`.keyboardShortcut(.escape, modifiers: [])` + `.hidden()`/零尺寸），点击时执行与 `.onExitCommand` 相同的退出闭包；`.keyboardShortcut` 通过 SwiftUI 的命令系统注册按键等价物，不依赖 `cancelOperation:` 沿视图责任链传播，比单独依赖 `.onExitCommand` 更可靠。保留 `.onExitCommand` 作为双重保险，不移除。
3. **clear 图标收起搜索框**：修正现有清除按钮的 action，在清空 `searchKeyword` 的同时把 `isSearchFieldExpanded` 置为 `false`（对应 FR-023）。
4. **点击标题栏空白区域退出**：给 `.principal` `ToolbarItem` 中的标题 `Text` 追加 `.onTapGesture`，仅当 `isSearchFieldExpanded && searchKeyword.trimmingCharacters(in: .whitespaces).isEmpty` 时执行退出闭包；关键词非空时点击不触发（对应 FR-024、Edge Cases）。「空白区域」的可实现范围限定为 `.principal` 标题文字本身的可点击区域——SwiftUI 工具栏 API 无法让业务代码对 NSToolbar 真正的空白像素区域做命中测试，这是本次分析确认的平台限制，已记录在 `research.md`。
5. 上述 4 项抽取为同一个私有方法 `exitSearch()`（`isSearchFieldExpanded = false; searchKeyword = ""`），供 ESC 按钮、clear 按钮、标题点击手势三处共用，避免重复逻辑（精准手术式修改，最小化改动面）。

**Scope**：仅 `macos/kepler/Kepler/Pages/MainPage.swift`（`searchFieldView`、`.principal` ToolbarItem、`ToolbarItemGroup(.primaryAction)` 结构调整）。不涉及 `services/vulcan/*`、`contracts/vulcan.proto`、`VulcanGRPCClient.swift`、`data-model.md` 描述的任何实体。

## Complexity Tracking

*无 Constitution Check 违规项，本节留空。*
