# Research: 位置目录索引与关键词搜索（vulcan 集成）

**Feature**: [spec.md](./spec.md) | **Plan**: [plan.md](./plan.md)

## 1. Swift 侧 gRPC 桩代码的真实生成方式（关键事实核查）

- **Decision**: 沿用 `MagneticGRPCClient.swift` / `Kepler/Generated/service.{pb,grpc}.swift` 已经采用的**手写**模式——即手工编写与 protoc 输出结构等价的 Swift `struct`（字段 + `init()`）、一个列出 `ServiceDescriptor`/`MethodDescriptor` 的枚举、一个客户端协议，并在 `VulcanGRPCClient.swift` 内手工实现 `SwiftProtobuf.Message` 所需的 `decodeMessage`/`traverse` 字段级编解码（`MagneticProtoMessage` 的写法）。
- **Rationale**: 实测核查 `macos/kepler/Kepler/Generated/service.pb.swift`、`service.grpc.swift` 与 `MagneticGRPCClient.swift`，其内容是纯手写代码（结构与命名精确对应 `.proto` 定义，但没有任何 protoc 插件特有的样板代码/版本头），而 `macos/kepler/Makefile` 的 `proto-gen` 目标依赖 `protoc-gen-swift`/`protoc-gen-grpc-swift` 两个插件，在本机核实**均未安装**（`which protoc-gen-swift` / `which protoc-gen-grpc-swift` 均为空，仅 `protoc` 本体存在）。也就是说 `make proto-gen` 目前实际上跑不通，Makefile 的注释与已提交的“生成”代码之间存在事实脱节；按宪章原则 II「源码为真相」，本特性以**已提交并可编译**的手写模式为准，不依赖假设已安装的插件。
- **Alternatives considered**:
  - 要求开发者安装 `protoc-gen-swift`/`grpc-swift` 命令行工具后真正跑 `make proto-gen` —— 会把「环境搭建」变成本特性的隐性前提，且与仓库当前已提交代码的实际来源不一致，超出「精准手术式修改」应有的改动面，予以否决（如未来项目决定统一迁移到真实 protoc 插件生成，应作为独立的工程基础设施特性处理）。
  - 使用 SwiftPB 的反射式动态编解码——增加运行时复杂度且脱离已建立的项目惯例，予以否决。

## 2. vulcan.proto 扩展设计

- **Decision**: 在既有 `vulcan.proto`（同一个文件、同一个 `VulcanService`）中追加：
  - `enum ErrorCode`：`ERROR_CODE_OK`、`ERROR_CODE_INVALID_ARGUMENT`、`ERROR_CODE_LOCATION_READONLY`、`ERROR_CODE_INDEX_IN_PROGRESS`、`ERROR_CODE_INDEX_NOT_READY`、`ERROR_CODE_INTERNAL_ERROR`
  - `IndexRequest { location_path }` / `IndexResponse { success, error_code, message, indexed_file_count }`
  - `SearchRequest { location_path, sub_dir, keyword, sort_by, ascending }` / `SearchResultItem { name, relative_path, is_directory, size, modified_time, kind }` / `SearchResponse { success, error_code, message, items, has_more, index_in_progress }`
  - `rpc UpdateIndex(IndexRequest) returns (IndexResponse);`
  - `rpc Search(SearchRequest) returns (SearchResponse);`
  完整内容见 `contracts/vulcan.proto`。
- **Rationale**: 复用同一个服务而不是新建 `VulcanIndexService`，因为它们共享同一个 vulcan_server 进程与连接生命周期，符合「vulcan 服务扩展了新功能」而非「新增一个服务」的需求表述；`error_code` 作为响应体字段而非仅依赖 gRPC transport status，是因为 spec.md FR-013 明确要求 Kepler 展示「vulcan 返回的错误码」这一业务语义的错误码，与连接失败等传输层错误（由 `VulcanGRPCClient.connectionState` 承载）是两个不同层次，需要分别建模才不会混淆。
- **Alternatives considered**:
  - 仅用 gRPC 标准 `grpc::StatusCode` 承载所有错误——无法表达「只读目录」「索引进行中」这类业务语义，且 spec 明确要求「简短错误信息 + 错误码」一起展示，标准 status code 数量太少、语义太宽泛，不满足需求，予以否决。

## 3. 索引存储与查询（sqlite schema）

- **Decision**: 每个位置目录下 `.vulcan/index.sqlite` 内建一张 `files` 表：`id`、`relative_path`（唯一，相对 location_path）、`parent_relative_path`、`name`、`name_lower`（用于不区分大小写匹配）、`is_directory`、`size`、`modified_time`、`kind`；对 `name_lower` 与 `parent_relative_path` 建索引。搜索查询为 `WHERE (sub_dir 前缀过滤) AND name_lower LIKE '%' || lower(keyword) || '%'`，按 `LIMIT 201` 取一条冗余行判定 `has_more`，再截断到 200 条返回。完整字段见 `data-model.md`。
- **Rationale**: 单表 + 两个索引足以支撑「按目录前缀过滤 + 关键词子串匹配 + 简单排序」的全部需求，符合「简洁优先」；显式存储 `name_lower` 而非依赖 sqlite `LIKE` 默认的 ASCII 级不区分大小写，是为了让中文及其它非 ASCII 文件名的大小写匹配行为可预测、可测试（sqlite 默认 `LIKE` 只对 ASCII A-Z/a-z 做不区分大小写折叠）。
- **Alternatives considered**:
  - 使用 sqlite FTS5 全文索引——为「文件名子串匹配」这种轻量场景引入了不必要的复杂度（分词、额外虚表维护），予以否决，除非未来需要跨字段/内容全文搜索。
  - 不落库，每次搜索现场遍历文件系统——违背需求「生成目录索引信息」「存储到 .vulcan 隐藏目录」的明确要求，且无法支撑「索引已建立/未建立」的状态判断，予以否决。

## 4. `UpdateIndex` 的执行模型（同步阻塞 vs 异步流式）

- **Decision**: `UpdateIndex` 是一个在 vulcan 服务端**阻塞至遍历与写库完成才返回**的 unary RPC；Kepler 侧通过 Swift `async`/`await` 发起该调用，调用期间不阻塞 UI 主线程与用户对该目录的正常浏览（浏览用的是既有本地 `FileManager` 逻辑，与该 RPC 调用完全独立的另一条路径），侧边栏对应「位置」条目的加载指示图标与该 RPC 调用的生命周期一一对应。
- **Rationale**: spec.md FR-002 要求的是「不阻塞浏览」而非「RPC 必须秒回」，FR-021 要求加载图标与「请求发出到收到响应」严格对应；同步阻塞式 RPC 是满足这两条要求最简单的实现，不需要额外的进度轮询/流式接口，符合「简洁优先」。
- **Alternatives considered**:
  - `UpdateIndex` 立即返回「已受理」，另起一个 streaming RPC 或轮询接口报告进度/完成——能提供更精细的进度反馈，但 spec 未要求进度百分比，只要求「加载中/完成」二元状态，增加的复杂度换不来需求收益，予以否决。

## 5. 并发去重（同一位置重复触发索引）

- **Decision**: 主要在 **Kepler 客户端**侧做去重——`PSMainPage`/`SidebarFolderRow` 维护「当前有进行中索引请求的位置 ID 集合」，重复点击/右键刷新同一位置时直接忽略，不发起新的 `UpdateIndex` 调用（对应 FR-020、Edge Cases）。vulcan 服务端**额外**用「每个位置路径一把互斥锁」做兜底保护——即使未来出现非 Kepler 客户端的并发调用，同一位置目录的索引写库也不会并发冲突（后到的请求等待前一个完成后基于最新文件系统状态重新执行，而不是共享同一次结果）。
- **Rationale**: 客户端去重解决了 spec 明确描述的「用户重复点击」场景，成本最低；服务端互斥锁是防止 sqlite 并发写入损坏数据的必要健壮性措施（多进程/多客户端共享同一 vulcan_server 时的现实风险），两者互补但职责清晰，不需要更复杂的请求合并/订阅机制。
- **Alternatives considered**:
  - 服务端维护「进行中请求 → 返回同一个 Future/共享结果」的合并语义——实现复杂度显著上升（需要跨 RPC 调用共享挂起状态），spec 未要求「合并结果」，只要求「不产生重复请求/不堆积任务」，予以否决。

## 6. 搜索结果的 Kepler 端展示方案

- **Decision**: `VulcanGRPCClient.search(...)` 返回的 `SearchResultItem` 数组，在 `PSMainPage` 侧一一映射为既有 `FileItem`（`name`/`isDirectory`/`fileSize`/`modificationDate`/`typeDescription` 直接对应；`icon` 通过 `NSWorkspace.shared.icon(forFile:)` 基于还原出的绝对路径重新取图标；`url` 由 `location_path` + `relative_path` 拼接还原）。搜索模式下，`ContentAreaView`/`FileTreeView`/`FileListHeaderView` 直接复用 Feature 006 已实现的组件渲染这份 `FileItem` 数组，网格/列表视图切换、列表表头排序、列宽拖动均自动获得，不新增一套搜索结果专用视图。
- **Rationale**: 这是本特性能保持「精准手术式修改」的关键——搜索结果在数据形状上与目录浏览结果完全一致（都是「文件/文件夹条目的集合」），没有理由重新实现一遍列表/网格渲染、排序、列宽逻辑；唯一的差异（结果条数上限提示、索引未完成提示、错误提示）通过在 `ContentAreaView` 外层追加的轻量提示条实现，不侵入既有组件内部。
- **Alternatives considered**:
  - 新建独立的 `SearchResultView`——会重复 Feature 006 刚建立的全部展示/排序/列宽代码，明显违反「简洁优先」，予以否决。

## 7. 工具栏搜索入口交互

- **Decision**: 搜索图标按钮放在 `ToolbarItemGroup(placement: .primaryAction)` 现有按钮组的最左侧（`showNewFolderSheet` 按钮之前）。点击后，该 `ToolbarItemGroup` 在「搜索激活」状态下只渲染一个展开的 `TextField` + 右侧条件性加载指示器/清除按钮，替代原有的新建文件夹/新建文件/排序/隐藏文件/网格列表切换等按钮（对齐 Finder「搜索时收起其它工具栏图标」的观感）；清空关键词、按 Esc 或再次点击图标退出搜索状态、恢复原按钮组。搜索入口仅在 `currentDirectory != nil`（即已选中某个位置并在浏览）时可用，与 Assumptions 一致。
- **Rationale**: 直接对应 spec.md FR-005 与 Assumptions 中「类似 Finder」「原地展开」「退出后恢复原有工具栏布局」的描述；复用现有 `panelState == .directory` 才显示这组按钮的既有条件分支，不新增额外的可见性状态维度。
- **Alternatives considered**:
  - 搜索框与其它按钮并存、不收起——在当前工具栏宽度下容易挤压其它图标，且与 spec 引用的 Finder 观感不符，予以否决。

## 8. C++ 端跨平台性与依赖

- **Decision**: `services/vulcan/indexer/` 新代码只使用 `std::filesystem` + 标准库 + `unofficial-sqlite3`（C API）+ `spdlog`，不引入平台专有 API，保持与 `converter/webp_converter.cpp` 等既有代码相同的跨平台约束（`services/vulcan` 仍需在 Windows/Linux 下可构建，即使本特性目前只有 Kepler/macOS 这一个消费方）。sqlite 访问不复用 `quark/quark/services/database/sqlite_service.*`（其 C API 包裹了 `quark::QKString` 等 quark 专有类型与 C ABI 导出宏，属于 Linux 桌面应用 quark 的内部基础设施，直接依赖会把无关的 quark 耦合引入 vulcan），改为直接使用 `unofficial::sqlite3::sqlite3` 提供的原生 `sqlite3.h` C API，保持 vulcan 自身依赖的独立性。
- **Rationale**: 与「源码为真相」「简洁优先」一致——`unofficial-sqlite3` 已经是仓库根 `vcpkg.json` 声明的依赖并有 `gravity` 模块的成功先例，直接复用同一 vcpkg 包比引入 quark 的封装层更简单、耦合更少。
- **Alternatives considered**:
  - 复用 quark 的 `MTSqliteService` 封装——需要额外链接 quark 相关目标/头文件，为一个独立的跨平台 gRPC 服务引入了 Qt 桌面应用生态的间接依赖，予以否决。
