# Tasks: `MTProxima` 与 `MTPdf` 内容区悬停取词集成

**Input**: Design documents from `/specs/026-hover-word-lookup/`

**Prerequisites**: `plan.md`（必需）, `spec.md`（必需）, `research.md`, `data-model.md`, `contracts/hover-lookup-bridge-contract.md`, `quickstart.md`

**Tests**: 本特性在 `plan.md` 与 `research.md` 中规划了无头单元测试目标 `hover_lookup_tests`，并在 Phase 6 完成编写与回归验证。

**语言（宪章《语言与文档规范》）**：任务描述 MUST 使用简体中文；文件路径、符号名、命令可保留英文。

**Organization**: 任务按用户故事（US1 → US2 → US3）分组，确保每个故事可独立实现、独立验证、增量交付。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（涉及不同文件，不依赖未完成任务）
- **[Story]**: 所属用户故事（`US1`、`US2`、`US3`；Setup / Foundational / Polish 阶段不加 Story 标签）
- 描述中均包含精确文件路径

---

## Phase 1: Setup（共享模块基础设施）

**Purpose**: 创建 `common/hover_lookup` 共享库结构与 CMake 依赖拓扑。

- [X] T001 创建 `common/hover_lookup` 与 `common/hover_lookup/tests` 目录结构
- [X] T002 编写 `common/hover_lookup/CMakeLists.txt`（定义静态库 `MTHoverLookup` 与无头测试目标 `hover_lookup_tests` 并注册 CTest），并在根目录 `CMakeLists.txt` 第 140 行 `add_subdirectory(common/i18n)` 后新增 `add_subdirectory(common/hover_lookup)` 且将 `add_subdirectory(tools/translator)` 调整至 `add_subdirectory(tools/pdf)` 之前

---

## Phase 2: Foundational（阻塞前置）

**Purpose**: 实现跨应用复用的悬停取词协调器 `HoverLookupClient`。

**⚠️ CRITICAL**: 在本阶段完成前，不可开始任何 User Story 集成。

- [X] T003 实现 `HoverLookupClient`（含 `enabled` 属性、`reportHover` 250ms 防抖与 `clipContext` 上下 120 字符截取、同查询键去重、空白/纯标点过滤、`cancelHover`、`updateAnchor` 50ms 节流、异步 `GET /health` 探测与 `MTTranslate` 自动拉起、`POST /v1/lookup` / `/v1/anchor` / `/v1/hide` 非阻塞发送）于 `common/hover_lookup/hover_lookup_client.h` 和 `common/hover_lookup/hover_lookup_client.cpp`

**Checkpoint**: 共享协调核心就绪，可开始按用户故事并行集成。

---

## Phase 3: User Story 1 - `MTProxima` 文本预览与文件列表悬停取词（Priority: P1）🎯 MVP

**Goal**: 在 `MTProxima` 接入 `MTHoverLookup`，支持文本预览区与文件列表名称文本的防抖悬停取词。

**Independent Test**: 启动 `translator_server`、`MTTranslate` 与 `MTProxima`，打开文本文件或目录列表并开启悬停取词，将鼠标停留在文本单词或文件名上约 250ms，验证 `MTTranslate` 自动显示释义且不破坏鼠标选词与文件双击交互。

### Implementation for User Story 1

- [X] T004 [US1] 在 `linux/proxima/CMakeLists.txt` 中链接 `MTHoverLookup` 并注入 `MTTRANSLATE_BUILD_EXECUTABLE="$<TARGET_FILE:MTTranslate>"`，在 `linux/proxima/main.cpp` 中实例化 `HoverLookupClient` 并注册为 QML 上下文属性 `hoverLookupClient`
- [X] T005 [P] [US1] 在 `linux/proxima/content/pages/files/TextPreviewPane.qml` 的 `TextArea` 中接入非侵入式 `HoverHandler`，调用 `positionAt(x, y)` 与 `mapToGlobal(x, y)` 上报 `sourceType: "text"`（移出时调用 `cancelHover()`）
- [X] T006 [P] [US1] 在 `linux/proxima/content/pages/files/FilesDetail.qml` 的文件名 `Text` 中接入非侵入式 `HoverHandler`，仅在 `x <= contentWidth` 时按比例映射字符偏移并上报 `sourceType: "file_list"`（超出空白或移出时调用 `cancelHover()`）

**Checkpoint**: 此时 User Story 1（MVP）已可用并可独立验证文本与文件列表悬停取词。

---

## Phase 4: User Story 2 - PDF 内容区与网页浏览区悬停取词（Priority: P2）

**Goal**: 为 `MTPdf`（独立窗口及 `MTProxima` 内嵌预览）与 `MTProxima` 网页浏览区（`WebEngineView`）接入非侵入式悬停取词，并在无文本层/跨域受限时静默跳过。

**Independent Test**: 打开含文本层的 PDF（独立 `MTPdf` 与 `MTProxima` 内嵌预览）及本地/在线网页，悬停正文词汇验证 `MTTranslate` 弹出释义；切换到无文本层扫描版 PDF 或空白背景验证无报错且主界面流畅。

### Implementation for User Story 2

- [X] T007 [P] [US2] 在 `tools/pdf/CMakeLists.txt` 中让 `MTPdfCore` 链接 `MTHoverLookup` 并为 `MTPdf` 注入 `MTTRANSLATE_BUILD_EXECUTABLE="$<TARGET_FILE:MTTranslate>"`，在 `tools/pdf/app/main.cpp` 中实例化并向 QML 上下文注入 `hoverLookupClient`
- [X] T008 [US2] 在 `tools/pdf/core/qml/PdfViewer.qml` 的每页 `paper` 中接入 `HoverHandler` 与不可见只读 `PdfSelection`（先 `±2px` 采样，空时水平 `±40px, ±3px` 采样），命中非空文本时上报 `sourceType: "pdf"`（无文本层或移出时静默跳过并 `cancelHover()`）
- [X] T009 [P] [US2] 在 `linux/proxima/content/pages/files/WebPane.qml` 的 `WebEngineView` 中接入 `HoverHandler` 与 `200ms` 节流 `Timer`，调用 `webView.runJavaScript` 执行 `document.caretRangeFromPoint(x, y)` 仅提取 `Node.TEXT_NODE` 上下文与 `startOffset` 并上报 `sourceType: "web"`（跨域受限/非文本节点/移出时静默跳过）

**Checkpoint**: 四类内容区（文本、文件列表、PDF、网页）均已支持悬停取词。

---

## Phase 5: User Story 3 - 取词开关、`MTTranslate` 自动拉起与主窗口吸附同步（Priority: P3）

**Goal**: 在 `MTProxima` 与 `MTPdf` 工具栏提供默认关闭的双语“取词”开关，支持开启时自动拉起 `MTTranslate`、关闭时隐藏窗口以及 `MTProxima` 主窗口移动/缩放时节流同步 `anchorRect`。

**Independent Test**: 未提前启动 `MTTranslate` 时点击工具栏“取词”开关验证自动拉起；拖动/缩放 `MTProxima` 验证左右吸附的 `MTTranslate` 等高同步跟随；关闭开关验证 `MTTranslate` 隐藏。

### Implementation for User Story 3

- [X] T010 [P] [US3] 在 `linux/proxima/content/pages/files/ContextualCommandBar.qml` 右侧新增可勾选“取词”开关 `ToolButton`（绑定 `hoverLookupClient.enabled`，含 `ToolTip` 提示）
- [X] T011 [P] [US3] 在 `tools/pdf/core/qml/PdfToolBar.qml` 右侧新增可勾选“取词”开关 `ToolButton`（绑定 `hoverLookupClient.enabled`，含 `ToolTip` 提示）
- [X] T012 [US3] 在 `linux/proxima/content/Main.qml` 中监听主窗口 `x`/`y`/`width`/`height` 与 `visibility` 变化同步 `hoverLookupClient.updateAnchor(...)`（最小化时调用 `cancelHover()`），并在 `common/i18n/translations/proxima_en_US.ts` 中为 `ContextualCommandBar` 与 `PdfToolBar` 补充“取词”/“开启悬停取词”/“关闭悬停取词”英文翻译条目

**Checkpoint**: 取词开关、`MTTranslate` 自动拉起与主窗口吸附同步全部就绪。

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: 编写共享协调模块无头单元测试，并完成全量构建与 CTest 回归验收。

- [X] T013 [P] 编写无头 `Qt6::Test` 套件（覆盖 `clipContext` 截断与边界、默认关闭不发送、防抖合并、同查询键去重、空白/标点过滤、`anchorRect` 节流、`setEnabled(false)` 发送 `/v1/hide` 及离线非阻塞）于 `common/hover_lookup/tests/hover_lookup_tests.cpp`
- [X] T014 执行 `cmake --preset macos`、`cmake --build build/macos --config Debug --target hover_lookup_tests MTPdf MTProxima MTTranslate translator_server` 与 `ctest --test-dir build/macos -R hover_lookup -V --build-config Debug`，确认构建与测试全部通过

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1, T001–T002)**: 无前置依赖，立即开始。
- **Foundational (Phase 2, T003)**: 依赖 Setup 完成；**阻塞**所有 User Story。
- **User Story 1 (Phase 3, T004–T006)**: 依赖 Foundational 完成；`T005`/`T006` 在 `T004` 注册上下文后可并行。
- **User Story 2 (Phase 4, T007–T009)**: 依赖 Foundational 完成；`T008` 依赖 `T007`（或可并行编写 QML 仅运行时依赖上下文），`T009` 依赖 `T004`。
- **User Story 3 (Phase 5, T010–T012)**: 依赖 `T004` 与 `T007`；`T010`/`T011`/`T012` 可并行。
- **Polish (Phase 6, T013–T014)**: `T013` 依赖 `T003`；`T014` 依赖全部任务完成。

### Parallel Opportunities

- Phase 3：`T005`（`TextPreviewPane.qml`）与 `T006`（`FilesDetail.qml`）文件互不冲突，可并行。
- Phase 4：`T007`（`tools/pdf` 链接与入口）与 `T009`（`WebPane.qml`）可并行。
- Phase 5：`T010`（`ContextualCommandBar.qml`）与 `T011`（`PdfToolBar.qml`）可并行。

---

## Parallel Example: User Story 1 & 3

```bash
# US1 并行示例：同时接入文本预览与文件列表悬停取词
Task: "T005 [P] [US1] 在 TextPreviewPane.qml 接入 HoverHandler"
Task: "T006 [P] [US1] 在 FilesDetail.qml 接入 HoverHandler"

# US3 并行示例：同时在 MTProxima 与 MTPdf 工具栏添加“取词”开关
Task: "T010 [P] [US3] 在 ContextualCommandBar.qml 添加取词开关"
Task: "T011 [P] [US3] 在 PdfToolBar.qml 添加取词开关"
```

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. 完成 Phase 1（Setup: T001–T002）与 Phase 2（Foundational: T003）。
2. 完成 Phase 3（User Story 1: T004–T006）。
3. **STOP and VALIDATE**：构建 `MTProxima` 验证文本预览与文件列表悬停取词。

### Incremental Delivery

1. Setup + Foundational → `MTHoverLookup` 协调底座就绪。
2. US1（T004–T006）→ 文本与文件列表悬停取词可用（MVP）。
3. US2（T007–T009）→ PDF 与网页悬停取词就绪。
4. US3（T010–T012）→ 工具栏取词开关、`MTTranslate` 自动拉起与主窗口吸附同步就绪。
5. Phase 6（T013–T014）→ 无头 `hover_lookup_tests` 与全目标构建回归通过。

---

## Notes

- 所有悬停捕获均须使用非侵入式 `HoverHandler`，严禁拦截鼠标点击、拖拽选词或滚轮滚动事件。
- 严禁在本特性中实现图片 OCR、跨系统第三方应用全局取词或修改 `024`/`025` 核心协议。
