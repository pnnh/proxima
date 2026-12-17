# 技术调研与决策（Phase 0）：轻量级 Qt PDF 阅读器（MTPdf）与主窗口内嵌预览

**Feature**: `022-qt-pdf-reader` | **Date**: 2026-12-16 | **Spec**: [spec.md](./spec.md)

本调研文档汇总实现 `tools/pdf`（`MTPdfCore` + `MTPdf`）及 `MTProxima` 内嵌集成所需的技术决策、依据与备选方案。所有涉及外部可观察行为的事项均已在用户需求与澄清中锁定，无未决 `[NEEDS CLARIFICATION]` 项。

---

## 1. 模块与 CMake 目标分层

- **Decision**: 在 `tools/pdf` 目录下定义两个 CMake 目标：
  1. `MTPdfCore`（`STATIC` 库 + `qt_add_qml_module`，URI 为 `MTPdf`，版本 `1.0`），封装核心 PDF QML 视图组件（`PdfViewer.qml`、`PdfPreviewPane.qml`、`PdfToolBar.qml`）及必要的 C++ 辅助模型/启动器。
  2. `MTPdf`（`qt_add_executable(MTPdf MACOSX_BUNDLE WIN32 MANUAL_FINALIZATION)`），链接 `MTPdfCore` 与 `MTPdfCoreplugin`，仅承载独立应用入口（`main.cpp`、命令行解析、`QFileOpenEvent` 拦截、多窗口管理及空状态引导 UI）。
  在根目录 `CMakeLists.txt` 中将 `add_subdirectory(tools/pdf)` 置于 `add_subdirectory(linux/proxima)` 之前，使 `MTProxima` 可直接链接 `MTPdfCore` 与 `MTPdfCoreplugin`。
- **Rationale**:
  - 静态 QML 模块复用避免了跨进程窗口嵌入（XEmbed / NSView）在 Linux Wayland、macOS、Windows 三端的焦点冲突与适配难题。
  - `MTPdfCore` 作为纯阅读核心层被 `MTProxima` 和 `MTPdf` 共同链接，早期共享同一套渲染与工具栏逻辑，后续 `MTPdf` 可独立演进完整菜单、侧边栏等功能而不污染 `MTProxima`。
  - 参照 `linux/proxima/CMakeLists.txt` 中的 `PROXIMA_ENABLE_WEBENGINE` 模式，可在 `MTProxima` 侧提供 `PROXIMA_ENABLE_PDF`（默认 `ON`）探测 `Qt6::Pdf` 与 `Qt6::PdfQuick` 并在未安装时优雅降级。
- **Alternatives considered**:
  - **动态库（SHARED）**：需额外处理三端符号导出宏、RPATH 及 `.app`/Windows 部署拷贝，增加构建复杂度；当前阶段静态库 + `qt_add_qml_module` 插件静态链接更简洁可靠。
  - **独立进程窗口嵌入主窗口**：跨平台原生窗口句柄嵌入极易引发快捷键失灵、HiDPI 缩放异常与渲染撕裂，已否定。

---

## 2. PDF 渲染与缩放交互模式

- **Decision**: 采用 Qt 官方 `Qt6::Pdf` 与 `Qt6::PdfQuick`（QML 模块 `QtQuick.Pdf` 中的 `PdfDocument` 与 `PdfMultiPageView`）进行页面加载与多页滚动渲染。本地路径统一通过 `QUrl::fromLocalFile(absolutePath)` 传入，缩放步进与边界沿用 `linux/proxima/content/pages/files/ImagePreviewPane.qml` 既有模式（初始 `1.0`，放大 `zoomFactor * 1.25` 上限 `4.0`，缩小 `zoomFactor / 1.25` 下限 `0.25`）。
- **Rationale**:
  - 用户已明确指定使用 Qt 官方自带 PDF 组件且本机已安装，长期定位为纯阅读器，无需 PDFium/Poppler/MuPDF 等额外 vcpkg 依赖。
  - `PdfMultiPageView` 原生支持多页连续滚动、异步瓦片渲染、HiDPI 适配及缩放（`renderScale` / `scaleToWidth`），开发成本最低且三端表现一致。
  - 沿用 `ImagePreviewPane.qml` 的缩放倍率参数可保证主窗口内嵌图片与 PDF 预览在缩放手感上完全一致（符合宪章原则 II 沿用既有模式）。
- **Alternatives considered**:
  - **直接集成 PDFium / Poppler**：依赖链重且需手写异步渲染管线与分块缓存，违背轻量快速交付目标。

---

## 3. 外部独立窗口拉起与可执行文件定位

- **Decision**: `MTProxima` 点击 PDF 上下文工具栏右侧“在独立窗口中打开”图标时，通过 C++ 工具类调用 `QProcess::startDetached(executable, { absoluteFilePath })` 启动独立 `MTPdf` 外部进程。可执行文件按以下优先级定位：
  1. `QCoreApplication::applicationDirPath()` 同级目录（Linux/Windows 同目录可执行文件，或 macOS `.app/Contents/MacOS/` 同级、或 `build/<preset>/tools/pdf/` 相邻产物）。
  2. 编译期通过 CMake `target_compile_definitions` 注入的构建路径宏 `MTPDF_BUILD_EXECUTABLE="$<TARGET_FILE:MTPdf>"`（作为开发态兜底）。
- **Rationale**:
  - `QProcess::startDetached` 创建完全独立的子进程，关闭 `MTProxima` 主窗口不会影响已打开的 `MTPdf` 窗口（满足用户明确选择“方案 A”及 SC-003）。
  - 结合同级目录探测与 CMake 构建期路径宏，兼顾开发调试期（`MTProxima` 与 `MTPdf` 位于 `build/<preset>` 不同子目录）与发布安装期（同级安装或 macOS Bundle 打包）的一键可用性。
- **Alternatives considered**:
  - **仅依赖 `PATH` 环境变量查找 `MTPdf`**：开发期与双击 `.app` 运行期往往不在 `PATH` 中，极易找不到可执行文件。

---

## 4. macOS Finder 文件打开与文档类型关联

- **Decision**:
  - 为 `MTPdf` 提供 `tools/pdf/app/macos/Info.plist.in`（通过 `MACOSX_BUNDLE_INFO_PLIST` 属性指定），在 `CFBundleDocumentTypes` 中声明 `LSItemContentTypes`（`com.adobe.pdf`）、`CFBundleTypeExtensions`（`pdf`）与 `CFBundleTypeRole`（`Viewer`）。
  - 在 `MTPdf` 独立应用中自定义 `QApplication` 子类（`PdfApplication`），重写 `event(QEvent *)` 拦截 `QEvent::FileOpen`，提取 `QFileOpenEvent::file()` 并投递给窗口管理器。
- **Rationale**:
  - macOS Finder 通过双击或“打开方式”启动 `.app` 时，不会把文件路径放入 `argv`，而是通过 Apple Event 触发 Qt 的 `QFileOpenEvent`。
  - 声明 `CFBundleDocumentTypes` 是系统识别 `MTPdf.app` 可打开 `.pdf` 文件的必要元数据。
- **Alternatives considered**:
  - **仅解析 `argc`/`argv`**：在 macOS Finder 双击打开 PDF 时完全无效，无法满足 FR-009。

---

## 5. 多独立窗口管理策略

- **Decision**: `MTPdf` 内部通过 `PdfWindowManager`（C++ 管理 `QQmlComponent` 或 `QQmlApplicationEngine` 创建多个独立窗口实例）管理窗口生命周期：
  - **无参数启动**：打开 1 个空状态独立窗口（窗口中央显示点击打开引导，选择本地 `.pdf` 后在当前空窗口加载显示）。
  - **命令行传参启动**：对传入的有效路径直接创建独立窗口加载显示（若路径无效则显示空状态窗口并提示错误）。
  - **运行中再次打开文件**（如 macOS `QFileOpenEvent` 再次触发）：若当前存在已加载文档的窗口，则新创建一个独立窗口显示新文件（满足用户决策“2. 新开一个独立窗口”与 FR-010）；若存在尚未加载任何文件的初始空窗口，可复用该空窗口或新开独立窗口（具体行为：直接新开独立窗口或仅在初始冷启动空窗口未加载时填充）。
  - 从 `MTProxima` 每次点击“在独立窗口中打开”时，每次均通过 `QProcess::startDetached` 拉起新进程，天然形成独立窗口。
- **Rationale**:
  - 由单一管理器持有窗口实例列表并在窗口 `closing` 后安全销毁，避免窗口对象泄漏或误覆盖已打开的 PDF 文档。
- **Alternatives considered**:
  - **单窗口直接替换 `source`**：违反用户明确指定的“新开一个独立窗口”要求。
