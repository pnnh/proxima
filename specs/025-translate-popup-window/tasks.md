# Tasks: 独立取词翻译窗口（MTTranslate）

**Input**: Design documents from `/specs/025-translate-popup-window/`

**Prerequisites**: `plan.md`（必需）, `spec.md`（必需）, `research.md`, `data-model.md`, `contracts/mttranslate-control-contract.md`, `quickstart.md`

**Tests**: 本特性在 `plan.md` 与 `research.md` 中规划了无头单元测试目标 `mttranslate_tests`，并在 Phase 6 收尾阶段完成编写与回归验证。

**语言（宪章《语言与文档规范》）**：任务描述 MUST 使用简体中文；文件路径、符号名、命令可保留英文。

**Organization**: 任务按用户故事（US1 → US2 → US3）分组，确保每个故事可独立实现、独立验证、增量交付。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（涉及不同文件，不依赖未完成任务）
- **[Story]**: 所属用户故事（`US1`、`US2`、`US3`；Setup / Foundational / Polish 阶段不加 Story 标签）
- 描述中均包含精确文件路径

---

## Phase 1: Setup（共享基础设施）

**Purpose**: 初始化 `tools/translator` 目录结构、macOS Bundle 描述与 CMake 构建目标。

- [X] T001 创建 `tools/translator/core`、`tools/translator/app/qml`、`tools/translator/app/macos`、`tools/translator/tests` 目录结构
- [X] T002 [P] 编写 `tools/translator/app/macos/Info.plist.in`（参考 `tools/pdf/app/macos/Info.plist.in` 配置 macOS Bundle 基础元数据，不包含 `CFBundleDocumentTypes`）
- [X] T003 编写 `tools/translator/CMakeLists.txt`（定义 `MTTranslateCore`、`MTTranslate`、`mttranslate_tests` 与 CTest 注册）并在根目录 `CMakeLists.txt` 第 143 行 `add_subdirectory(tools/pdf)` 后追加 `add_subdirectory(tools/translator)`

---

## Phase 2: Foundational（阻塞前置）

**Purpose**: 定义所有用户故事共享的核心数据结构、枚举与契约模型。

**⚠️ CRITICAL**: 在本阶段完成前，不可开始任何 User Story 实现。

- [X] T004 定义 `WindowMode`（含字符串序列化/反序列化）、`AnchorGeometry`、`PlacementInput`、`PlacementResult`、`LookupEntryView`、`LookupStatus`、`LookupDisplayState` 与 `ControlCommand` 核心类型于 `tools/translator/core/types.h`

**Checkpoint**: 核心模型就绪，可开始按用户故事并行或顺序推进。

---

## Phase 3: User Story 1 - 独立单窗口展示与中英双向查词（Priority: P1）🎯 MVP

**Goal**: 交付可独立编译运行的 `MTTranslate` 竖向单窗口应用，支持内置手动查词、调用 `services/translator`（024）并展示中英双向词典释义及服务离线/未命中提示。

**Independent Test**: 启动 `translator_server` 与 `MTTranslate`（无需启动 `MTProxima` / `MTPdf`），在窗口顶部输入框查询英文单词与中文词汇，验证竖向窗口（默认 `320×440`）内 300ms 内展示匹配词条、音标、词典来源与释义；关闭 `translator_server` 后再次查询验证明确离线提示且不崩溃。

### Implementation for User Story 1

- [X] T005 [P] [US1] 实现 `TranslatorClient`（基于 `QNetworkAccessManager` 对接 `127.0.0.1:18900` 的 `GET /health` 与 `POST /v1/lookup`，支持 `word` 与 `text`+`cursorOffset`、`3000ms` 超时、单调 `requestId` 递增与主动 `abort()` 旧请求）于 `tools/translator/core/translator_client.h` 和 `tools/translator/core/translator_client.cpp`
- [X] T006 [US1] 实现 `LookupController` 核心查词状态机（管理 `Idle`/`Loading`/`Found`/`NotFound`/`ServiceUnavailable`/`Error` 状态、丢弃过期 `requestId`、过滤纯空白输入、暴露给 QML 的 `Q_PROPERTY` 与 `Q_INVOKABLE lookupWord`）于 `tools/translator/core/lookup_controller.h` 和 `tools/translator/core/lookup_controller.cpp`
- [X] T007 [P] [US1] 实现 `TranslatePopupWindow.qml` 基础单窗口竖向布局（默认 `320×440`，最小 `260×320`，紧凑标题栏含拖动与关闭/隐藏、轻量手动查词输入框、可滚动释义列表及加载/未命中/服务离线状态视图）于 `tools/translator/app/qml/TranslatePopupWindow.qml`
- [X] T008 [US1] 实现 `MTTranslate` 应用入口（解析 `--service-url`、`--control-port`、`--help`、`--version`，创建 `QQmlApplicationEngine` 并注入 `lookupController`）于 `tools/translator/app/main.cpp`

**Checkpoint**: 此时 User Story 1（MVP）已完整可用并可独立构建测试。

---

## Phase 4: User Story 2 - 三种窗口定位与交互模式（Priority: P2）

**Goal**: 实现自由置顶拖动（`Pinned`）、跟随鼠标且不抢占焦点（`FollowMouse`）以及吸附 `MTProxima` 主窗口左侧/右侧等高（`DockLeft` / `DockRight`），并在 Linux Wayland 下提供优雅降级提示。

**Independent Test**: 向 `MTTranslate` 传入模拟光标坐标与 `anchorRect`，依次切换四种状态：验证 `Pinned` 可标题栏拖动且始终置顶；`FollowMouse` 避让光标、边缘翻转/裁剪进 `availableGeometry` 且不抢占焦点；`DockLeft`/`DockRight` 紧贴 `anchorRect` 左右外侧并保持等高。

### Implementation for User Story 2

- [X] T009 [P] [US2] 实现 `WindowPlacement::compute()` 纯函数几何计算（`Pinned`、`FollowMouse` 默认偏移 `(+16, +16)` 与四边翻转/裁剪、`DockLeft`/`DockRight` 与 `anchorRect` 等高贴合及空间不足翻转/裁剪、Wayland `globalPositioningSupported == false` 时不移动）于 `tools/translator/core/window_placement.h` 和 `tools/translator/core/window_placement.cpp`
- [X] T010 [US2] 在 `LookupController` 中集成定位状态管理（维护 `mode`、`anchorRect`、`cursorPos`、`globalPositioningSupported` 平台检测、模式切换/锚点更新/手动拖动自动回退 `Pinned`、发出 `placementChanged` 信号）于 `tools/translator/core/lookup_controller.h` 和 `tools/translator/core/lookup_controller.cpp`
- [X] T011 [US2] 在 `TranslatePopupWindow.qml` 中补充模式切换控件（置顶/跟随/左吸附/右吸附）、窗口置顶标志（`Qt.WindowStaysOnTopHint`）与被动弹出不抢占焦点（`FollowMouse` 下 `Qt.WindowDoesNotAcceptFocus` 且不调用 `requestActivate()`）、边缘拖拽缩放及 Wayland 降级提示条于 `tools/translator/app/qml/TranslatePopupWindow.qml`

**Checkpoint**: User Story 1 与 User Story 2 均已独立可用。

---

## Phase 5: User Story 3 - 跨进程轻量控制通道与双语同步（Priority: P3）

**Goal**: 提供 `127.0.0.1:18901` 本地 HTTP/JSON 控制接收端供外部进程推送查词、坐标、主窗口 `anchorRect` 与显隐指令，支持单例激活保护，并接入 `MTI18n` 实现与 `MTProxima` 同步的双语界面。

**Independent Test**: 使用 `curl` 调用 `MTTranslate` 本地控制接口 `/health`、`/v1/lookup`、`/v1/anchor`、`/v1/mode`、`/v1/show`、`/v1/hide`，验证窗口显隐、定位与查词响应；在 `MTProxima` 切换中英文语言，验证 `MTTranslate` 界面文案同步切换。

### Implementation for User Story 3

- [X] T012 [P] [US3] 实现 `ControlServer`（基于 `QTcpServer` 监听 `127.0.0.1:<controlPort>`，支持 `GET /health`、`POST /v1/lookup`、`POST /v1/anchor`、`POST /v1/mode`、`POST /v1/show`、`POST /v1/hide` 及 `400`/`404`/`405` 错误响应，严格对齐 `specs/025-translate-popup-window/contracts/mttranslate-control-contract.md`）于 `tools/translator/core/control_server.h` 和 `tools/translator/core/control_server.cpp`
- [X] T013 [US3] 在 `tools/translator/app/main.cpp` 中接入 `ControlServer` 与单例探测（绑定端口失败时探测 `GET /health` `"service":"mt-translate"` 并发送 `POST /v1/show` 后退出，非同类进程占用则报错退出）并将控制指令连接至 `LookupController` 与 QML 窗口显隐
- [X] T014 [P] [US3] 集成 `MTI18n`（在 `tools/translator/app/main.cpp` 中复用 `LanguageManager` 调用 `applyLanguage()` / `attachEngine()` / `startWatching()`，确保 `TranslatePopupWindow.qml` 与 C++ 状态文案使用 `qsTr()` / `tr()`）并在 `common/i18n/translations/proxima_en_US.ts` 中补充 `MTTranslate` 全部英文翻译条目

**Checkpoint**: 所有用户故事均已完整实现并可独立验证。

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: 完成无头单元测试覆盖与全量构建/联调验收。

- [X] T015 [P] 编写无头 `Qt6::Test` 测试套件（覆盖 `WindowPlacement` 四边裁剪/多屏/左右等高吸附/Wayland 降级、`ControlServer` 全端点与错误码、`TranslatorClient` + `LookupController` 命中/未命中/服务离线/请求防乱序）于 `tools/translator/tests/mttranslate_tests.cpp`
- [X] T016 执行 `cmake --preset macos`、`cmake --build build/macos --config Debug --target MTTranslate mttranslate_tests translator_server` 与 `ctest --test-dir build/macos -R mttranslate -V --build-config Debug`，并对照 `specs/025-translate-popup-window/quickstart.md` 完成联调验证

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1, T001–T003)**: 无前置依赖，立即开始。
- **Foundational (Phase 2, T004)**: 依赖 Setup 完成；**阻塞**所有 User Story。
- **User Story 1 (Phase 3, T005–T008)**: 依赖 Foundational 完成。
- **User Story 2 (Phase 4, T009–T011)**: 依赖 Foundational 完成；`T010`/`T011` 在 `US1` 创建的 `LookupController`/`TranslatePopupWindow.qml` 基础上增量增强。
- **User Story 3 (Phase 5, T012–T014)**: 依赖 Foundational 完成；`T013`/`T014` 接入 `main.cpp` 及翻译资源文件。
- **Polish (Phase 6, T015–T016)**: `T015` 依赖 `MTTranslateCore` 核心类就绪；`T016` 依赖全部实现与测试任务完成。

### Parallel Opportunities

- Phase 1：`T002` 可与目录创建后的准备工作并行。
- Phase 3 (US1)：`T005`（`TranslatorClient`）与 `T007`（`TranslatePopupWindow.qml` 基础布局）文件互不冲突，可并行实现。
- Phase 4 (US2)：`T009`（`WindowPlacement` 纯函数）可与 US1 收尾或其它独立头文件开发并行。
- Phase 5 (US3)：`T012`（`ControlServer`）与 `T014`（`MTI18n` / `proxima_en_US.ts`）涉及不同文件，可并行执行。

---

## Parallel Example: User Story 1 & 3

```bash
# US1 并行示例：同时编写网络客户端与 QML 基础界面
Task: "T005 [P] [US1] 实现 TranslatorClient 于 tools/translator/core/translator_client.*"
Task: "T007 [P] [US1] 实现 TranslatePopupWindow.qml 基础单窗口竖向布局"

# US3 并行示例：同时编写本地 HTTP 控制接收端与双语翻译条目
Task: "T012 [P] [US3] 实现 ControlServer 于 tools/translator/core/control_server.*"
Task: "T014 [P] [US3] 集成 MTI18n 并更新 common/i18n/translations/proxima_en_US.ts"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. 完成 Phase 1（Setup: T001–T003）与 Phase 2（Foundational: T004）。
2. 完成 Phase 3（User Story 1: T005–T008）。
3. **STOP and VALIDATE**：构建 `MTTranslate` 并连接 `translator_server` 独立验证竖向窗口与手动查词。

### Incremental Delivery

1. Setup + Foundational → 骨架就绪。
2. US1（T005–T008）→ 独立单窗口查词可用（MVP）。
3. US2（T009–T011）→ 三种窗口定位模式与防抢焦点就绪。
4. US3（T012–T014）→ 跨进程本地控制通道、单例保护与双语同步就绪。
5. Phase 6（T015–T016）→ 无头 `mttranslate_tests` 与 `quickstart.md` 端到端回归通过。

---

## Notes

- 带 `[P]` 标记的任务仅表示可与同阶段其他文件互不重叠的任务并行，仍须遵守各自前置依赖。
- 严格禁止在本特性中提前实现 `MTProxima` / `MTPdf` 内容区悬停取词（留待 `026-hover-word-lookup`）。
