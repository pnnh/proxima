---

description: "Task list template for feature implementation"
---

# Tasks: 位置目录索引与关键词搜索（vulcan 集成）

**Input**: Design documents from `/specs/007-vulcan-index-search/`

**Prerequisites**: [plan.md](./plan.md)（必需）、[spec.md](./spec.md)（必需，用户故事）、[research.md](./research.md)、[data-model.md](./data-model.md)、[contracts/vulcan.proto](./contracts/vulcan.proto)、[quickstart.md](./quickstart.md)

**Tests**: 本特性不新增自动化测试任务 —— `research.md` 已确认 vulcan（C++）与 Kepler（Swift）均无既有测试基础设施；验证改为按 `quickstart.md` 场景手动执行。

**语言（宪章原则 I）**：任务描述使用简体中文；文件路径、符号名、命令保留英文。

**Organization**: 任务按用户故事分组；本特性横跨两个代码库（`services/vulcan` C++、`macos/kepler` Swift），Foundational 阶段先分别打通两端的契约与客户端骨架，再进入各用户故事的 UI/业务逻辑实现。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（不同文件，且不依赖尚未完成的任务）
- **[Story]**: 所属用户故事（US1–US6，对应 spec.md 的 User Story 1–6）

## 关于 [P] 标记的说明

- `services/vulcan` 侧新增文件（`indexer/index_service.*`、`indexer/search_service.*`、`CMakeLists.txt`）与 `macos/kepler` 侧新增文件（`vulcan.pb.swift`、`vulcan.grpc.swift`、`VulcanGRPCClient.swift`）分属不同语言、不同构建系统、不同文件，两条轨道在 `vulcan.proto` 契约定稿（T003）后**可并行推进**。
- `macos/kepler/Kepler/Pages/MainPage.swift` 是 Feature 006 已确立的「页面级子视图同文件内定义」惯例延续，本特性绝大多数 Kepler 侧改动仍集中在这一个文件中，因此同文件内的任务**不标记 `[P]`**，即使概念上相对独立。
- vulcan 侧的 `indexer/index_service.*` 与 `indexer/search_service.*` 是两个独立文件、互不依赖对方代码（各自独立打开同一个 sqlite 文件），可标记为 `[P]`。

## Path Conventions

- vulcan 契约：`services/vulcan/protocol/vulcan.proto`
- vulcan 新增实现：`services/vulcan/indexer/`、`services/vulcan/server/service_impl.{h,cpp}`、`services/vulcan/CMakeLists.txt`
- vulcan 构建命令：`cmake --preset macos && cmake --build --preset macos --target vulcan_server`
- Kepler 新增/修改：`macos/kepler/Kepler/Generated/vulcan.{pb,grpc}.swift`、`macos/kepler/Kepler/Services/VulcanGRPCClient.swift`、`macos/kepler/Kepler/Pages/MainPage.swift`
- Kepler 构建命令：`cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`
- 验证依据：`specs/007-vulcan-index-search/quickstart.md`

---

## Phase 1: Setup

**Purpose**: 确认两端改动前的基线均可正常构建

- [X] T001 运行 `cmake --preset macos && cmake --build --preset macos --target vulcan_server`，确认改动前 vulcan 基线构建成功，记录为对比基准
- [X] T002 运行 `cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`，确认改动前 Kepler 基线 `BUILD SUCCEEDED`，记录为对比基准

---

## Phase 2: Foundational（阻塞性前置任务）

**Purpose**: 打通 vulcan↔Kepler 的索引/搜索契约与客户端骨架，六个用户故事均依赖此阶段

**⚠️ CRITICAL**: 本阶段全部完成前，不得开始任何用户故事的任务

### vulcan（C++）侧

- [X] T003 按 `contracts/vulcan.proto` 扩展 `services/vulcan/protocol/vulcan.proto`：新增 `ErrorCode` 枚举、`IndexRequest`/`IndexResponse`/`SearchRequest`/`SearchResultItem`/`SearchResponse` 消息、`UpdateIndex`/`Search` 两个 RPC；保持既有 `ConvertRequest`/`ConvertResponse`/`ConvertWebP`/`ConvertSvg` 不变
- [X] T004 在 `services/vulcan/CMakeLists.txt` 中新增 `find_package(unofficial-sqlite3 CONFIG REQUIRED)`，新增 `vulcan_indexer` 静态库目标（源文件见 T005/T006）并链接 `unofficial::sqlite3::sqlite3`、`spdlog::spdlog`；`vulcan_server` 目标新增链接 `vulcan_indexer`（依赖 T003 生成的新 proto 类型可被 indexer 引用）
- [X] T005 [P] 实现 `services/vulcan/indexer/index_service.h`/`.cpp`：遍历 `location_path`（`std::filesystem`，跳过 `.vulcan` 自身，对应 FR-016），在 `.vulcan/index.sqlite` 中建表（`files`/`meta`，见 `data-model.md` 第 1 节）、upsert 遍历到的条目、删除已不存在的历史行、更新 `meta.status`（`in_progress`/`ready`/`failed`）；检测目录只读/无写入权限时返回 `ErrorCode::ERROR_CODE_LOCATION_READONLY`（FR-003/FR-017）；内部维护「每个 `location_path` 一把互斥锁」，避免并发 `UpdateIndex` 同时写同一 sqlite 文件（research.md §5 服务端兜底）（依赖 T004）
- [X] T006 [P] 实现 `services/vulcan/indexer/search_service.h`/`.cpp`：只读打开 `.vulcan/index.sqlite`，按 `sub_dir` 前缀过滤 + `name_lower LIKE` 关键词匹配查询（`LIMIT 201` 判定 `has_more`，截断至 200 条返回，对应 FR-007/FR-008）；索引库不存在或 `meta.status = in_progress` 时返回 `index_in_progress`/`ERROR_CODE_INDEX_NOT_READY`（FR-009/FR-012）（依赖 T004）
- [X] T007 扩展 `services/vulcan/server/service_impl.h`/`.cpp`：新增 `UpdateIndex`/`Search` 方法覆写，参数校验（空 `location_path` 返回 `ERROR_CODE_INVALID_ARGUMENT`），分别委托给 `index_service`/`search_service`，并将结果/错误码写入 protobuf 响应（依赖 T005、T006）
- [X] T008 运行 `cmake --build --preset macos --target vulcan_server`，确认新增代码后 vulcan_server 构建成功、无编译错误（依赖 T003–T007）

### Kepler（Swift）侧

- [X] T009 [P] 新增 `macos/kepler/Kepler/Generated/vulcan.pb.swift`：手写 `Vulcan_ErrorCode` 枚举、`Vulcan_IndexRequest`/`Vulcan_IndexResponse`/`Vulcan_SearchRequest`/`Vulcan_SearchResultItem`/`Vulcan_SearchResponse` 结构体（字段与 `contracts/vulcan.proto` 一一对应），风格严格对齐既有 `Kepler/Generated/service.pb.swift`（依赖 T003 契约定稿，可与 vulcan 侧 T004–T008 并行）
- [X] T010 新增 `macos/kepler/Kepler/Generated/vulcan.grpc.swift`：手写 `VulcanService`（`ServiceDescriptor` + 按 `.proto` 声明顺序排列的 `MethodDescriptor` 列表：`ConvertWebP`/`ConvertSvg`/`UpdateIndex`/`Search`）与 `VulcanServiceClient` 协议（只需声明 `updateIndex(request:)`/`search(request:)` 两个方法），风格对齐既有 `Kepler/Generated/service.grpc.swift`（依赖 T009）
- [X] T011 新增 `macos/kepler/Kepler/Services/VulcanGRPCClient.swift`：对齐 `MagneticGRPCClient.swift` 结构——`shared` 单例、`connectionState`（`disconnected/connecting/connected/error`）、`connect(host:port:)`/`disconnect()`；`updateIndex(locationPath:) async throws -> Vulcan_IndexResponse`、`search(locationPath:subDir:keyword:sortBy:ascending:) async throws -> Vulcan_SearchResponse`；并手写 5 个新消息类型的 `SwiftProtobuf.Message` 编解码扩展（`decodeMessage`/`traverse`，对齐 `MagneticProtoMessage` 写法，供 `ProtobufSerializer`/`ProtobufDeserializer` 使用）（依赖 T010）
- [X] T012 运行 `cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`，确认新增 `VulcanGRPCClient.swift` 后 `BUILD SUCCEEDED`（依赖 T011）

**Checkpoint**: vulcan 新增 RPC 可构建运行，Kepler 具备调用这两个 RPC 的客户端能力；可以开始用户故事实现

---

## Phase 3: User Story 1 - 位置目录建立/更新索引 (Priority: P1) 🎯 MVP

**Goal**: 用户点击侧边栏「位置」条目时自动触发索引建立/更新，过程异步不阻塞浏览，进行中在该条目最右侧显示加载指示

**Independent Test**: 按 `quickstart.md`「场景 A」验证：点击此前未索引的位置后正常浏览不受影响、一段时间后出现 `.vulcan/index.sqlite`、加载图标随请求生命周期出现/消失、vulcan 不可用时不影响浏览

### Implementation for User Story 1

- [X] T013 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中新增 `@State private var indexingLocationIDs: Set<PersistentIdentifier> = []`（对应 `data-model.md` 第 3 节）
- [X] T014 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增私有方法 `refreshLocationIndex(_ folder: SavedFolder)`：若 `folder.id` 已在 `indexingLocationIDs` 中则直接返回（去重，对应 FR-020）；否则加入该集合，异步调用 `VulcanGRPCClient.shared.updateIndex(locationPath: folder.path)`，无论成功/失败/抛错，完成后都从集合中移除该 `folder.id`；在 `navigateToSavedFolder(_:)` 内调用该方法（依赖 Foundational T011、T013）
- [X] T015 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `SidebarFolderRow` 中新增入参 `isIndexing: Bool`，在行最右侧（`Spacer()` 之后/替代处）条件渲染系统原生加载指示图标（如 `ProgressView().controlSize(.small)`），`isIndexing == true` 时显示（依赖 Foundational 完成）
- [X] T016 [US1] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `SidebarView` 调用 `SidebarFolderRow(...)` 处，传入 `isIndexing: indexingLocationIDs.contains(folder.id)`（`SidebarView` 需新增 `indexingLocationIDs` 入参并在 `PSMainPage` 处传递）（依赖 T013、T015）
- [ ] T017 [US1] 按 `specs/007-vulcan-index-search/quickstart.md`「场景 A」手动验证（依赖 T014、T016）

**Checkpoint**: User Story 1（索引建立/更新 MVP）应可独立运行与验证

---

## Phase 4: User Story 2 - 按关键词搜索当前位置目录 (Priority: P1)

**Goal**: 工具栏搜索入口展开为输入框，输入关键词后调用 vulcan 搜索并在内容区域展示结果

**Independent Test**: 按 `quickstart.md`「场景 B」验证：搜索图标可展开输入框、大小写不同的关键词返回相同结果、子目录范围限定生效、清空/退出恢复正常浏览

### Implementation for User Story 2

- [X] T018 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中新增搜索相关 `@State`：`isSearchFieldExpanded`、`searchKeyword`、`searchResults: [FileItem]`（对应 `data-model.md` 第 3 节，其余搜索状态在 US4/US6 补充）
- [X] T019 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `ToolbarItemGroup(placement: .primaryAction)` 现有按钮组最左侧（`showNewFolderSheet` 按钮之前）新增搜索图标按钮，点击切换 `isSearchFieldExpanded`；`currentDirectory == nil` 时禁用（对应 FR-005、Assumptions）（依赖 T018）
- [X] T020 [US2] 在同一 `ToolbarItemGroup` 中，`isSearchFieldExpanded == true` 时改为渲染一个绑定 `$searchKeyword` 的展开 `TextField`（替代新建文件夹/新建文件/排序/隐藏文件/网格列表切换等按钮），支持按 Esc、清空后自动、或再次点击图标退出并恢复原按钮组（依赖 T019）
- [X] T021 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增私有方法 `performSearch()`：由 `.onChange(of: searchKeyword)` 触发（关键词为空/仅空白时不发起请求，对应 Edge Cases），调用 `VulcanGRPCClient.shared.search(locationPath:subDir:keyword:)`（`locationPath` 取当前 `selectedFolderID` 对应 `SavedFolder.path`，`subDir` 由 `currentDirectory` 相对该位置目录计算），将 `SearchResponse.items` 逐条映射为既有 `FileItem`（`url` 由 `locationPath` + `relative_path` 拼接还原，`icon` 用 `NSWorkspace.shared.icon(forFile:)` 重新取图标）写入 `searchResults`（依赖 T018、Foundational T011）
- [X] T022 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage.body` 中，根据 `isSearchFieldExpanded && !searchKeyword.trimmingCharacters(in: .whitespaces).isEmpty` 判定是否处于「搜索模式」，`ContentAreaView` 的 `fileItems` 入参在搜索模式下改为 `searchResults`，否则为既有 `fileItems`（依赖 T021）
- [X] T023 [US2] 清空 `searchKeyword` 或退出 `isSearchFieldExpanded` 时，确认内容区域自动恢复为搜索前的正常目录浏览视图（依赖 T020、T022，对应 FR-015）
- [ ] T024 [US2] 按 `specs/007-vulcan-index-search/quickstart.md`「场景 B」手动验证（依赖 T021、T022、T023）

**Checkpoint**: User Story 1 与 User Story 2 应均可独立运行与验证

---

## Phase 5: User Story 3 - 搜索结果排序 (Priority: P2)

**Goal**: 搜索结果以列表视图展示时可点击表头排序，复用 Feature 006 已实现的排序/表头/列宽交互

**Independent Test**: 按 `quickstart.md`「场景 C」验证：点击各表头排序效果与浏览普通目录列表一致；网格视图下不显示表头

### Implementation for User Story 3

- [X] T025 [US3] 验证搜索模式下 `ContentAreaView`→`FileTreeView`（列表视图）对 `searchResults` 派生的 `FileItem` 数组直接复用既有 `sortedItems`/`FileListHeaderView`/列宽拖动逻辑，无需修改 Feature 006 组件代码；若发现搜索场景下的边界问题（例如 `FileTreeNode` 对搜索结果中的目录展开子项时的行为），在 `macos/kepler/Kepler/Pages/MainPage.swift` 中做最小适配（依赖 US2 T022）
- [ ] T026 [US3] 按 `specs/007-vulcan-index-search/quickstart.md`「场景 C」手动验证（依赖 T025）

**Checkpoint**: User Story 1–3 应均可独立运行与验证

---

## Phase 6: User Story 4 - 搜索状态与结果边界提示 (Priority: P2)

**Goal**: 搜索进行中显示加载指示，结果超过 200 条或索引未完成时给出对应提示

**Independent Test**: 按 `quickstart.md`「场景 D」验证：加载图标随请求生命周期显示/消失；`has_more`/索引未完成两种提示可被明确区分

### Implementation for User Story 4

- [X] T027 [US4] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中新增 `@State private var searchInFlight: Bool = false`，在 `performSearch()`（US2 T021）调用前后置为 `true`/`false`；搜索框（US2 T020 的 `TextField`）右侧根据 `searchInFlight` 条件显示系统原生加载指示图标（对应 FR-010）（依赖 US2 T020、T021）
- [X] T028 [US4] 新增 `@State private var searchHasMore: Bool = false`、`@State private var searchIndexInProgress: Bool = false`，在 `performSearch()` 中解析 `SearchResponse.hasMore`/`indexInProgress` 写入（依赖 US2 T021）
- [X] T029 [US4] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增结果边界提示条视图，搜索模式下置于 `ContentAreaView` 下方：`searchIndexInProgress` 为真时显示「索引未完成，请稍后重试」，否则 `searchHasMore` 为真时显示「结果过多，请优化关键词」（二者互斥，索引未完成优先，对应 FR-011/FR-012）（依赖 T028）
- [ ] T030 [US4] 按 `specs/007-vulcan-index-search/quickstart.md`「场景 D」手动验证（依赖 T027、T029）

**Checkpoint**: User Story 1–4 应均可独立运行与验证

---

## Phase 7: User Story 5 - 位置目录右键菜单：移除位置与手动刷新索引 (Priority: P2)

**Goal**: 侧边栏「位置」条目支持右键菜单移除位置或手动刷新索引

**Independent Test**: 按 `quickstart.md`「场景 E」验证：右键菜单含两项；移除不影响 `.vulcan` 数据；手动刷新触发索引且重复点击不产生重复请求

### Implementation for User Story 5

- [X] T031 [US5] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `SidebarFolderRow` 中新增入参 `onRemove: (SavedFolder) -> Void`、`onRefreshIndex: (SavedFolder) -> Void`，并新增 `.contextMenu { Button("移除位置") { onRemove(folder) }; Button("刷新位置索引") { onRefreshIndex(folder) } }`（对应 FR-018）（依赖 Foundational 完成，US1 T015 已引入的 `isIndexing` 入参保持不变）
- [X] T032 [US5] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `SidebarView` 新增 `onRemoveFolder`/`onRefreshIndex` 入参并透传给每个 `SidebarFolderRow`；`PSMainPage` 调用 `SidebarView(...)` 处传入对应实现（依赖 T031）
- [X] T033 [US5] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中实现：`removeSavedFolder(_ folder: SavedFolder)`（仅 `modelContext.delete(folder)`，不触碰该目录下的 `.vulcan` 数据，对应 FR-019）；将 US1 T014 的 `refreshLocationIndex(_:)` 直接复用为「刷新位置索引」菜单项的处理函数（无需新增方法，验证其去重逻辑对手动触发同样生效，对应 FR-020）（依赖 T032、US1 T014）
- [ ] T034 [US5] 按 `specs/007-vulcan-index-search/quickstart.md`「场景 E」手动验证（依赖 T033）

**Checkpoint**: User Story 1–5 应均可独立运行与验证

---

## Phase 8: User Story 6 - vulcan 服务异常时的错误提示 (Priority: P3)

**Goal**: vulcan 服务不可用或返回业务错误时，内容区域展示简短错误信息与错误码

**Independent Test**: 按 `quickstart.md`「场景 F」验证：服务未启动时搜索有明确错误提示；只读位置有专属提示且搜索入口被禁用

### Implementation for User Story 6

- [X] T035 [US6] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中新增 `@State private var searchErrorMessage: String? = nil`、`@State private var searchErrorCode: Int32? = nil`；在 `performSearch()`（US2 T021）与 `refreshLocationIndex(_:)`（US1 T014）中捕获 `VulcanGRPCClient` 抛出的连接错误与响应中 `errorCode != .ok` 的业务错误，写入这两个状态（对应 FR-013）（依赖 US2 T021、US1 T014）
- [X] T036 [US6] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中新增内容区域错误提示视图：`searchErrorMessage != nil` 时显示简短说明文字与 `searchErrorCode`，替代搜索结果/结果边界提示的展示位置（依赖 T035）
- [X] T037 [US6] 特别处理 `errorCode == .locationReadonly`：对应位置的搜索入口（US2 T019 的搜索按钮，作用域限定到该位置）判定为禁用状态并提示「该位置不支持搜索（只读）」，而非展示为普通错误（对应 FR-017）（依赖 T035、US2 T019）
- [ ] T038 [US6] 按 `specs/007-vulcan-index-search/quickstart.md`「场景 F」手动验证（依赖 T036、T037）

**Checkpoint**: 六个用户故事均应可独立运行与验证

---

## Phase 9: Polish & Cross-Cutting Concerns

**Purpose**: 跨故事的最终构建与范围自查

- [X] T039 运行 `cmake --build --preset macos --target vulcan_server` 与 `cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`，确认两端全部改动后均构建成功、无错误（依赖 T001–T038 全部完成）
- [ ] T040 [P] 按 `specs/007-vulcan-index-search/quickstart.md` 完整走查场景 A–F（依赖 T039）
- [X] T041 [P] 对照 `AGENTS.md` 2.3「精准手术式修改」自查 `services/vulcan/*` 与 `macos/kepler/Kepler/**/*.swift` 的 diff：确认改动仅限于本特性新增/必要修改的代码，未触及既有 `converter/` 转换逻辑、`ConvertWebP`/`ConvertSvg`、Feature 006 已实现的排序/列宽组件内部实现（依赖 T039）

---

## Phase 10: Increment — 搜索工具栏布局与取消交互修复 (2026-09-04)

**Goal**: 修复 spec.md 2026-09-04 澄清补充的 3 项遗漏行为——搜索展开时不隐藏其它工具栏按钮、Esc 可靠退出、clear 图标同时收起搜索框、新增点击标题栏空白区域退出（对应 FR-005 更新、FR-022~FR-024）

**Independent Test**: 按 `quickstart.md` 场景 B 新增的第 2、6–10 条验证点手动验证

**Scope**: 仅 `macos/kepler/Kepler/Pages/MainPage.swift`，不涉及 vulcan（C++）侧或 `contracts/vulcan.proto`

### Implementation

- [X] T042 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中新增私有方法 `exitSearch()`：`isSearchFieldExpanded = false; searchKeyword = ""`，抽取为共享退出逻辑，供 T044/T045/T046 复用
- [X] T043 [US2] 修改 `ToolbarItemGroup(placement: .primaryAction)` 结构：将 `if isSearchFieldExpanded { searchFieldView } else { <新建文件夹/新建文件/排序/隐藏文件/网格列表切换等按钮> }` 改为并列渲染——搜索展开时 `searchFieldView` 与其余按钮同时显示，不再二选一（对应 FR-005 更新）；窗口过窄时依赖系统原生工具栏溢出菜单，不新增自适应宽度代码（依赖 T042）
- [X] T044 [US2] 修正 `searchFieldView` 中清除按钮（`xmark.circle.fill`）的 `action`，改为调用 `exitSearch()`（而不是仅清空 `searchKeyword`），使点击 clear 图标同时收起搜索框（对应 FR-023）（依赖 T042）
- [X] T045 [US2] 在 `searchFieldView` 中新增一个不可见的 `Button(action: exitSearch)`，附加 `.keyboardShortcut(.escape, modifiers: [])` 并隐藏其可视形态（如 `.frame(width: 0, height: 0)` + `.opacity(0)` 或 `.buttonStyle(.plain).hidden()`）；同时将既有 `.onExitCommand` 闭包也改为调用 `exitSearch()`，两条路径并存作为双重保险（对应 FR-022，research.md §10）（依赖 T042）
- [X] T046 [US2] 给 `.principal` `ToolbarItem` 中显示 `principalTitle`/`"Kepler"` 的 `Text` 追加 `.onTapGesture`：仅当 `isSearchFieldExpanded && searchKeyword.trimmingCharacters(in: .whitespaces).isEmpty` 为真时调用 `exitSearch()`；关键词非空时点击不触发任何行为（对应 FR-024、Edge Cases，research.md §11）（依赖 T042）
- [X] T047 运行 `cd macos/kepler && xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build`，确认修复后 `BUILD SUCCEEDED`（依赖 T043–T046）
- [ ] T048 按 `specs/007-vulcan-index-search/quickstart.md` 场景 B 第 2、6–10 条手动验证（其它按钮常驻可见、ESC 退出、clear 图标同时收起、空白区域点击的两种情形、溢出菜单可用性）（依赖 T047）
- [X] T049 对照 `AGENTS.md` 2.3「精准手术式修改」自查本次 diff：确认改动仅集中在 `searchFieldView`、`.principal` ToolbarItem、`ToolbarItemGroup(.primaryAction)` 结构调整，未触及 `VulcanGRPCClient.swift`、`services/vulcan/*`、Feature 006 已实现的排序/列宽组件（依赖 T047）

**Checkpoint**: 三个待修复的交互缺口全部修复，User Story 2 的搜索工具栏行为与 spec.md 最新版本一致

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**：无依赖，立即开始
- **Foundational (Phase 2)**：依赖 Setup 完成；**阻塞**全部用户故事；内部 vulcan 轨道（T003–T008）与 Kepler 轨道（T009–T012，依赖 T003）在契约定稿后可并行推进
- **User Story 1 (Phase 3)**：依赖 Foundational 完成；不依赖其它用户故事
- **User Story 2 (Phase 4)**：依赖 Foundational 完成；不依赖 US1（可与 US1 并行开发，但共享同一 `MainPage.swift` 文件，建议顺序实现以降低合并冲突）
- **User Story 3 (Phase 5)**：依赖 US2（需要 `searchResults`/搜索模式已存在）
- **User Story 4 (Phase 6)**：依赖 US2（扩展 `performSearch()`）
- **User Story 5 (Phase 7)**：依赖 US1（复用 `refreshLocationIndex(_:)` 与 `isIndexing` 机制）
- **User Story 6 (Phase 8)**：依赖 US2（扩展 `performSearch()`）与 US1（扩展 `refreshLocationIndex(_:)`）
- **Polish (Phase 9)**：依赖全部六个用户故事完成
- **Increment (Phase 10)**：依赖 Phase 9 已完成的既有实现（在其基础上做行为修正）；仅涉及 US2 范围内的工具栏/搜索框代码，不依赖 US1/US3–US6 的新增工作

### 用户故事依赖说明

与 spec.md 中「无强制依赖、各自独立可测」的一般原则不同，本特性因数据/触发逻辑复用（`refreshLocationIndex`、`searchResults`、`performSearch`）而存在真实的实现顺序依赖，建议按 **US1 → US2 → US3 → US4 → US5 → US6** 顺序实现，与 spec.md 的优先级顺序一致；每个故事完成后仍可按其 Independent Test 独立验证。

### Parallel Opportunities

- Foundational 阶段：`T005`/`T006`（vulcan 索引/搜索实现）可并行；整个 vulcan 轨道（T003 完成后的 T004–T008）与整个 Kepler 轨道（T009–T012）可并行推进
- 除 Foundational 阶段已注明的 `[P]` 外，其余任务均集中在 `MainPage.swift` 单文件或存在真实实现顺序依赖，不建议并行
- Polish 阶段的 `T040`（quickstart 走查）与 `T041`（diff 自查）可并行，均需在 `T039` 构建通过之后
- Increment 阶段：`T043`–`T046` 均改动 `searchFieldView`/工具栏同一区域，不建议并行；`T048`（quickstart 验证）与 `T049`（diff 自查）可并行，均需在 `T047` 构建通过之后

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. 完成 Phase 1: Setup（T001–T002）
2. 完成 Phase 2: Foundational（T003–T012，关键阻塞项，含 vulcan 新 RPC 与 Kepler 客户端骨架）
3. 完成 Phase 3: User Story 1（T013–T017）
4. **停下并验证**：按 quickstart 场景 A 独立测试「点击位置触发索引 + 加载指示」
5. 视需要先行提交评审（此时已验证 vulcan↔Kepler 的索引链路端到端可用，是后续搜索能力的地基）

### Incremental Delivery

1. Setup + Foundational 完成 → vulcan↔Kepler 契约与客户端就绪
2. 加入 User Story 1 → 独立验证 → 索引建立/更新 MVP
3. 加入 User Story 2 → 独立验证 → 核心搜索能力可用
4. 加入 User Story 3 → 独立验证 → 搜索结果可排序
5. 加入 User Story 4 → 独立验证 → 加载/边界提示完善
6. 加入 User Story 5 → 独立验证 → 位置管理与手动刷新
7. 加入 User Story 6 → 独立验证 → 异常场景兜底
8. Polish 阶段收尾：两端全量构建 + 完整 quickstart 走查 + diff 范围自查

---

## Notes

- **T017/T024/T026/T030/T034/T038/T040/T048（quickstart 手动 GUI 验证）保持未勾选**：实现代理所在环境无法截图/可视化操作，无法亲眼确认 Kepler 侧的表头、搜索框展开、加载图标、右键菜单、ESC/clear/点击空白区域退出等界面效果。已完成的替代验证：① 两端代码全部通过编译（`cmake --build ... vulcan_server`、`xcodebuild ... build` 均 `BUILD SUCCEEDED`，见 T039、T047）；② vulcan 服务端逻辑通过一个临时 gRPC 测试客户端做了真实的端到端调用验证（启动 vulcan_server、对真实测试目录执行 `UpdateIndex`/`Search`，核对了索引文件数、关键词大小写不敏感匹配、`sub_dir` 范围过滤、LIKE 特殊字符转义、只读目录返回 `ERROR_CODE_LOCATION_READONLY`、从未建索引返回 `ERROR_CODE_INDEX_NOT_READY`、`.vulcan` 自身不被收录等场景，全部符合预期；测试脚手架验证后已从 `services/vulcan/CMakeLists.txt` 移除，不在最终 diff 中）；③ Phase 10 的 diff 自查（T049）确认改动范围精确匹配计划、并发现并修正了一处文档注释错位问题。Kepler 侧的实际 GUI 交互效果仍需你在本机运行 Kepler.app 并按 `quickstart.md` 逐项核对后手动勾选。
- 本特性同时改动两个代码库（`services/vulcan` C++、`macos/kepler` Swift），Foundational 阶段是唯一存在真正跨语言并行机会的阶段；进入用户故事阶段后改动几乎全部集中在 Kepler 的 `MainPage.swift`，`[P]` 标记因此非常少
- `[Story]` 标签仅用于追溯任务与用户故事的对应关系；因存在真实的方法复用依赖（`refreshLocationIndex`/`performSearch`），实际执行顺序不可随意打乱
- 每个 Phase 完成后建议提交一次代码变更，便于回滚与审查
- 「移除位置」不清理 `.vulcan` 索引数据、不新增「删除索引」RPC——这是已澄清的既定范围，任务中不包含相关实现
- 避免事项：不要在 Foundational 阶段之前编写任何用户故事的 UI/业务代码；不要在 vulcan 端引入 macOS-only API（保持跨平台可构建）；不要在 Kepler 端假设 `protoc-gen-swift`/`protoc-gen-grpc-swift` 已安装并可直接生成代码（T009–T010 是手写任务，不是运行 `make proto-gen`）
