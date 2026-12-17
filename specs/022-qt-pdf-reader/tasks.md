# Tasks: 轻量级 Qt PDF 阅读器（MTPdf）与主窗口内嵌预览

**Input**: Design documents from `/specs/022-qt-pdf-reader/`

**Prerequisites**: [plan.md](./plan.md), [spec.md](./spec.md), [research.md](./research.md), [data-model.md](./data-model.md), [contracts/pdf-reader-contract.md](./contracts/pdf-reader-contract.md), [quickstart.md](./quickstart.md)

**Tests**: 本特性未要求先行编写自动化测试套件，验证以构建检查与 [quickstart.md](./quickstart.md) 端到端场景验收为主。

**语言（宪章《语言与文档规范》）**：任务描述 MUST 使用简体中文；文件路径、符号名、命令可保留英文。

**Organization**: 任务按用户故事（US1、US2、US3）分组，确保每个故事均可独立实现与独立验收。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（涉及不同文件、无未完成前置依赖）
- **[Story]**: 任务所属用户故事（`[US1]`、`[US2]`、`[US3]`）
- 每条任务均包含精确的仓库相对文件路径

---

## Phase 1: Setup（共享基础设施）

**Purpose**: 建立 `tools/pdf` 目录骨架与根 CMake 构建接入。

- [x] T001 创建目录结构：`tools/pdf/core/qml`、`tools/pdf/app/qml`、`tools/pdf/app/macos`
- [x] T002 编写 `tools/pdf/CMakeLists.txt`，配置 `Qt6`（`Core`、`Gui`、`Qml`、`Quick`、`QuickControls2`、`QuickDialogs2`、`Widgets`、`Pdf`、`PdfQuick`）依赖，定义 `MTPdfCore`（`STATIC` + `qt_add_qml_module`，URI `MTPdf` 1.0）与 `MTPdf`（`qt_add_executable(MTPdf MACOSX_BUNDLE WIN32 MANUAL_FINALIZATION)`）构建目标
- [x] T003 更新根目录 `CMakeLists.txt`，在 `add_subdirectory(linux/proxima)` 之前添加 `add_subdirectory(tools/pdf)`

---

## Phase 2: Foundational（阻塞性核心共享模块）

**Purpose**: 实现 `MTProxima` 与 `MTPdf` 共用的核心 PDF 阅读 QML 组件与依赖链接。

**⚠️ CRITICAL**: 所有用户故事均依赖本阶段完成后方可开展。

- [x] T004 [P] 实现核心 PDF 阅读组件 `tools/pdf/core/qml/PdfViewer.qml`（基于 `QtQuick.Pdf` 的 `PdfDocument` 与 `PdfMultiPageView`，提供 `source`、`zoomFactor` `[0.25, 4.0]`、`zoomIn()`、`zoomOut()`、`status`、`errorString`、`hasDocument`、`loadFailed` 信号及损坏/无效文件错误展示）
- [x] T005 [P] 实现早期共享缩放工具栏 `tools/pdf/core/qml/PdfToolBar.qml`（提供“缩小”、“放大”按钮并与关联的 `PdfViewer` 联动）
- [x] T006 更新 `linux/proxima/CMakeLists.txt`：添加 `PROXIMA_ENABLE_PDF` 开关与 `Qt6::Pdf` / `Qt6::PdfQuick` 探测，链接 `MTPdfCore` 与 `MTPdfCoreplugin`，并注入编译宏 `MTPDF_BUILD_EXECUTABLE="$<TARGET_FILE:MTPdf>"`

**Checkpoint**: 共享核心模块 `MTPdfCore` 就绪，各用户故事可独立推进。

---

## Phase 3: User Story 1 - 主窗口内嵌 PDF 预览与上下文工具栏缩放 (Priority: P1) 🎯 MVP

**Goal**: 在 `MTProxima` 主窗口中双击或通过地址栏打开本地 `.pdf` 文件时，直接在主窗口预览区渲染 PDF，并与顶部上下文工具栏联动实现放大与缩小。

**Independent Test**: 启动 `MTProxima` 并打开本地 `.pdf` 文件，确认主窗口直接渲染 PDF 内容，顶部上下文工具栏切换为 `PDF` 模式且“放大”/“缩小”按钮可即时调整缩放比例。

### Implementation for User Story 1

- [x] T007 [P] [US1] 实现内嵌预览适配器 `tools/pdf/core/qml/PdfPreviewPane.qml`（绑定 `navigationSession.pdfUrl`，暴露 `zoomIn()` / `zoomOut()`，并将 `loadFailed` 转发至 `navigationSession.reportError()`）
- [x] T008 [P] [US1] 扩展 `linux/proxima/content/sources/navigation_session.h` 与 `linux/proxima/content/sources/navigation_session.cpp`：`classifyLocalMode()` 新增 `.pdf`（大小写不敏感）返回 `"pdfPreview"`，新增 `pdfUrl` 只读属性并在 `loadPreviewPayload()` 中通过 `QUrl::fromLocalFile()` 赋值
- [x] T009 [US1] 更新 `linux/proxima/main.cpp`，导入 `MTPdfCoreplugin` 静态 QML 插件并向 QML 上下文暴露 `proximaPdfEnabled` 属性
- [x] T010 [US1] 更新 `linux/proxima/content/pages/files/ContextualCommandBar.qml`，新增 `profile === "pdfPreview"`（标签 `PDF`）并在左侧添加“缩小”、“放大”按钮
- [x] T011 [US1] 更新 `linux/proxima/content/pages/files/FilesPage.qml`，在 `commandBarProfile` 与 `syncActiveToUi()` 中接入 `"pdfPreview"` 与 `PdfPreviewPane`，实现 `cmdPdfZoomIn()`、`cmdPdfZoomOut()`

**Checkpoint**: User Story 1（MVP）可独立构建并验收内嵌 PDF 预览与缩放。

---

## Phase 4: User Story 2 - 独立运行 `MTPdf` 应用与空状态/启动传参 (Priority: P2)

**Goal**: 实现独立可运行的跨平台 `MTPdf` 应用，支持无参数空状态引导选文件、命令行传参直接加载、macOS Finder 文件事件及多独立窗口打开，早期工具栏与内嵌模式保持一致。

**Independent Test**: 分别以无参数双击、命令行传参及 macOS Finder 打开方式启动 `MTPdf`，验证空状态选文件、直接渲染、工具栏缩放及打开新文件时新开独立窗口。

### Implementation for User Story 2

- [x] T012 [P] [US2] 创建 macOS 文档类型关联模板 `tools/pdf/app/macos/Info.plist.in`（声明 `CFBundleDocumentTypes` 关联 `com.adobe.pdf` / `pdf`），并在 `tools/pdf/CMakeLists.txt` 中为 `MTPdf` 配置 `MACOSX_BUNDLE_INFO_PLIST`
- [x] T013 [P] [US2] 实现独立主窗口 `tools/pdf/app/qml/PdfMainWindow.qml`（复用 `PdfToolBar` 与 `PdfViewer`，无文档时窗口中央显示“点击打开 PDF 文件”引导与 `FileDialog` 过滤 `*.pdf`，加载失败时清晰提示错误）
- [x] T014 [P] [US2] 实现 `tools/pdf/app/pdf_application.h` 与 `tools/pdf/app/pdf_application.cpp`（子类化 `QApplication` 拦截 macOS `QEvent::FileOpen` 并发射 `fileOpenRequested(QString)`）
- [x] T015 [US2] 实现多窗口管理器 `tools/pdf/app/pdf_window_manager.h` 与 `tools/pdf/app/pdf_window_manager.cpp`（支持无参空窗口、命令行/Finder 路径直开、重复打开文件时新开独立窗口及窗口关闭后自动释放）
- [x] T016 [US2] 实现独立应用入口 `tools/pdf/app/main.cpp`（集成 `PdfApplication`、`QCommandLineParser` 位置参数解析与 `PdfWindowManager`）

**Checkpoint**: User Story 2 可独立构建并验收 `MTPdf` 独立应用的全部启动与多窗口行为。

---

## Phase 5: User Story 3 - 从主窗口内嵌预览一键在独立窗口打开 (Priority: P3)

**Goal**: 在 `MTProxima` PDF 上下文工具栏右侧提供图标按钮，点击后以独立外部进程拉起 `MTPdf` 并打开当前 PDF 文件，主窗口关闭不影响独立窗口存活。

**Independent Test**: 在 `MTProxima` 内嵌预览 PDF 时点击工具栏右侧图标，验证外部 `MTPdf` 进程启动并显示同一份 PDF；再次点击新开独立窗口；关闭 `MTProxima` 后独立窗口继续运行。

### Implementation for User Story 3

- [x] T017 [P] [US3] 实现跨平台外部启动器 `tools/pdf/core/pdf_launcher.h` 与 `tools/pdf/core/pdf_launcher.cpp`（校验本地文件存在性，按同级目录 -> macOS Bundle -> `MTPDF_BUILD_EXECUTABLE` 顺序定位 `MTPdf`，通过 `QProcess::startDetached` 拉起独立进程并返回可读错误信息）
- [x] T018 [US3] 在 `linux/proxima/main.cpp` 中注册 `pdfLauncher` 上下文属性；在 `linux/proxima/content/pages/files/ContextualCommandBar.qml` 的 `pdfPreview` 工具栏右侧添加“在独立窗口中打开”图标按钮，并在 `linux/proxima/content/pages/files/FilesPage.qml` 中实现 `cmdPdfOpenExternal()`（失败时调用 `activeSession.reportError(...)`）

**Checkpoint**: User Story 3 完成，所有用户故事（US1–US3）均已闭环。

---

## Phase 6: Polish & 端到端验证

**Purpose**: 跨端构建校验与异常边界全量回归。

- [ ] T019 执行本机 CMake 配置与双目标编译（`cmake --preset macos && cmake --build --preset macos --target MTProxima MTPdf`），并按 `specs/022-qt-pdf-reader/quickstart.md` 完成全部场景与边界用例验收（中文/空格路径、损坏 PDF、外部进程失败、多窗口存活）

---

## Dependencies & Execution Order

### Phase Dependencies

1. **Setup (Phase 1)**: 无前置依赖 — 立即开始。
2. **Foundational (Phase 2)**: 依赖 Setup 完成 — 阻塞所有后续用户故事。
3. **User Story 1 (Phase 3, P1)** 与 **User Story 2 (Phase 4, P2)**: 均依赖 Phase 2 完成；两者涉及不同目录（`linux/proxima` + `PdfPreviewPane.qml` vs `tools/pdf/app`），可并行开发，也可按 P1 → P2 顺序交付。
4. **User Story 3 (Phase 5, P3)**: 依赖 Phase 2 及 US1（工具栏与预览态）、US2（`MTPdf` 可执行产物）就绪后进行端到端联调。
5. **Polish (Phase 6)**: 依赖 US1–US3 全部完成。

---

## Parallel Execution Examples

- **Phase 2 并行组**：`T004`（`PdfViewer.qml`）与 `T005`（`PdfToolBar.qml`）可同时编写。
- **User Story 1 并行组**：`T007`（`PdfPreviewPane.qml`）与 `T008`（`navigation_session.*`）无文件冲突，可并行开发。
- **User Story 2 并行组**：`T012`（`Info.plist.in`）、`T013`（`PdfMainWindow.qml`）与 `T014`（`pdf_application.*`）可同时开发，完成后汇聚至 `T015` 与 `T016`。

---

## Implementation Strategy

### MVP First（优先交付 User Story 1）

1. 完成 **Phase 1 (Setup)** 与 **Phase 2 (Foundational)**。
2. 完成 **Phase 3 (User Story 1)** 后即可编译 `MTProxima` 并验收主窗口内嵌 PDF 预览与缩放（MVP 闭环）。
3. 随后增量交付 **Phase 4 (User Story 2)** 独立应用 `MTPdf`，最后完成 **Phase 5 (User Story 3)** 外部一键打开联动与 **Phase 6** 端到端验证。
