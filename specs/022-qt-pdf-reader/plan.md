# Implementation Plan: 轻量级 Qt PDF 阅读器（MTPdf）与主窗口内嵌预览

**Branch**: `022-qt-pdf-reader` | **Date**: 2026-12-16 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/022-qt-pdf-reader/spec.md`

## Summary

在 `tools/pdf` 目录下构建轻量级 Qt 6 纯 PDF 阅读器模块与独立应用 `MTPdf`，并通过根目录 `CMakeLists.txt` 的 `add_subdirectory` 纳入 Linux / macOS / Windows 三端构建。技术上采用“静态 QML 核心模块（`MTPdfCore`，基于官方 `Qt6::Pdf` / `Qt6::PdfQuick`）+ 独立应用外壳（`MTPdf`）”分层架构：`MTProxima` 链接 `MTPdfCore` 实现主窗口内嵌 PDF 预览并与顶部 [ContextualCommandBar.qml](file:///Users/Larry/Projects/PROXIMA/proxima/linux/proxima/content/pages/files/ContextualCommandBar.qml) 联动缩放；工具栏右侧图标按钮通过 `QProcess::startDetached` 拉起独立的 `MTPdf` 外部进程；`MTPdf` 支持无参空状态点击打开、命令行传参直接加载、macOS `QFileOpenEvent` / `Info.plist` 文档关联及多窗口并发打开。

## Technical Context

**Language/Version**: C++23 + QML（Qt 6，当前 macOS 环境为 Qt 6.12.0，CMake 最低要求 3.29）  
**Primary Dependencies**: `Qt6::Core`、`Qt6::Gui`、`Qt6::Qml`、`Qt6::Quick`、`Qt6::QuickControls2`、`Qt6::QuickDialogs2`、`Qt6::Pdf`、`Qt6::PdfQuick`（无需新增 vcpkg 依赖）  
**Storage**: 无（纯内存运行时状态，不新增本地持久化或配置存储）  
**Testing**: CMake 三端构建验证 + [quickstart.md](./quickstart.md) 端到端场景手工/脚本验收（含路径/启动器单元测试）  
**Target Platform**: Linux、macOS（含 Finder `FileOpen` 事件与 `.app` Bundle 文档关联）、Windows 三端桌面平台  
**Project Type**: 跨平台 Qt 共享 QML 模块库（`MTPdfCore`）+ 独立桌面应用（`MTPdf`）+ 主窗口应用（`MTProxima`）集成  
**Performance Goals**: 轻量级即时预览与异步页面渲染（依托 `PdfMultiPageView` 原生异步瓦片渲染），独立窗口启动不阻塞主窗口  
**Constraints**: 纯阅读器定位（不包含编辑/批注/保存）；早期独立工具栏与内嵌模式保持一致；重复打开新文件必须新开独立窗口  
**Scale/Scope**: 新增 `tools/pdf/` 目录及核心/独立应用目标；最小化修改根目录 `CMakeLists.txt` 与 `linux/proxima/` 预览路由（`NavigationSession`、`FilesPage.qml`、`ContextualCommandBar.qml`）

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

### 原则 I–VI 逐条核对（Pre-Design & Post-Design）

| 宪章条款 | 核对结果 | 说明 |
| :--- | :---: | :--- |
| **I. 显式需求是唯一授权范围** | ✅ 通过 | 严格覆盖 `spec.md` FR-001 ~ FR-011，未引入编辑、批注、大纲、搜索、拖拽打开等未授权功能 |
| **II. 未决策不得默认，Assumption 不得充当决策** | ✅ 通过 | 所有外部可观察行为（`Qt6::Pdf`、外链独立进程、`startDetached`、多窗口打开）均由用户明确决策；缩放步进/边界（初始 `1.0`，`* 1.25` / `/ 1.25`，范围 `[0.25, 4.0]`）直接沿用 [ImagePreviewPane.qml](file:///Users/Larry/Projects/PROXIMA/proxima/linux/proxima/content/pages/files/ImagePreviewPane.qml#L7-L11) 既有模式 |
| **III. 推荐不是批准** | ✅ 通过 | 未将未确认建议写入规范或计划 |
| **IV. 内部细节低摩擦，外部行为高控制** | ✅ 通过 | 以下纯内部细节由 Agent 自主决定并单行记录：`MTPdfCore` 静态库命名与目录结构、`PdfApplication` / `PdfWindowManager` / `PdfLauncher` 类名及开发态路径宏 `MTPDF_BUILD_EXECUTABLE` |
| **V. 最小必要修改与实施边界** | ✅ 通过 | 仅在 `tools/pdf/` 新增模块，并在根 `CMakeLists.txt` 与 `linux/proxima/`（`CMakeLists.txt`、`main.cpp`、`navigation_session.*`、`FilesPage.qml`、`ContextualCommandBar.qml`）做最小必要集成 |
| **VI. 预授权质量基线不得发明产品语义** | ✅ 通过 | 为新增外部入口（CLI 参数、文件存在性校验、损坏 PDF 加载、外部进程启动失败）做输入校验与异常提示，不改变既有错误语义 |

### 判定程序 (a)–(e) 核查

- **(a) 外部可观察行为**：内嵌预览入口、工具栏缩放与外链按钮、独立应用空状态/传参/Finder/多窗口均已在 `spec.md` 与用户两轮澄清中锁定，无未决项。
- **(b) 公共契约/数据模型/权限**：契约已固化于 [pdf-reader-contract.md](./contracts/pdf-reader-contract.md) 与 [data-model.md](./data-model.md)，不涉及库表或权限模型。
- **(c) 安全/隐私/认证**：不涉及网络请求、认证或敏感数据存储。
- **(d) 依赖/部署/运维**：仅使用用户已指定并确认本机已安装的 Qt 官方 `Qt6::Pdf` / `Qt6::PdfQuick` 组件，不修改 `vcpkg.json`。
- **(e) 成本/性能量级**：采用原生 `PdfMultiPageView` 与按需拉起独立进程，无额外常驻后台开销。

**结论**：Pre-Design 与 Post-Design 门禁均 **PASSED**，无 `[NEEDS CLARIFICATION]` 残留。

## Project Structure

### Documentation (this feature)

```text
specs/022-qt-pdf-reader/
├── plan.md                              # 本文件（/speckit-plan 产物）
├── research.md                          # Phase 0 技术调研与决策
├── data-model.md                        # Phase 1 运行时数据模型
├── quickstart.md                        # Phase 1 端到端验证指南
├── contracts/
│   └── pdf-reader-contract.md           # Phase 1 模块、CLI 与集成契约
├── checklists/
│   └── requirements.md                  # 规范质量检查清单
└── spec.md                              # 功能规范
```

### Source Code (repository root)

```text
CMakeLists.txt                                      # 添加 add_subdirectory(tools/pdf)（置于 linux/proxima 之前）

tools/pdf/
├── CMakeLists.txt                                  # 定义 MTPdfCore (STATIC + QML 模块) 与 MTPdf (可执行应用)
├── core/
│   ├── pdf_launcher.h / pdf_launcher.cpp           # 跨平台外部拉起 MTPdf 工具类（供 MTProxima 使用）
│   └── qml/
│       ├── PdfViewer.qml                           # 基于 QtQuick.Pdf 的核心阅读视图（加载、缩放、错误态）
│       ├── PdfPreviewPane.qml                      # MTProxima 内嵌适配器（对接 navigationSession）
│       └── PdfToolBar.qml                          # 早期统一工具栏（缩小、放大）
└── app/
    ├── main.cpp                                    # QCommandLineParser + PdfApplication 入口
    ├── pdf_application.h / pdf_application.cpp     # 拦截 macOS QEvent::FileOpen
    ├── pdf_window_manager.h / pdf_window_manager.cpp # 多独立窗口实例生命周期管理
    ├── macos/
    │   └── Info.plist.in                           # 声明 CFBundleDocumentTypes (com.adobe.pdf / .pdf)
    └── qml/
        └── PdfMainWindow.qml                       # 独立窗口外壳（工具栏、空状态点击打开引导、FileDialog、PdfViewer）

linux/proxima/
├── CMakeLists.txt                                  # 探测 Qt6::Pdf/PdfQuick，链接 MTPdfCore 与 MTPdfCoreplugin
├── main.cpp                                        # 注册 PdfLauncher 上下文属性及静态 QML 插件导入
└── content/
    ├── sources/
    │   ├── navigation_session.h                    # 新增 pdfUrl 属性
    │   └── navigation_session.cpp                  # classifyLocalMode 新增 .pdf -> "pdfPreview"
    └── pages/files/
        ├── ContextualCommandBar.qml                # 新增 "pdfPreview" 工具栏（缩小、放大 + 右侧独立窗口图标按钮）
        └── FilesPage.qml                           # 注册 pdfPreviewComponent、命令转发与 profile 映射
```

**Structure Decision**: 采用单仓模块化分层结构。`tools/pdf/core` 产出 `MTPdfCore` 静态 QML 模块供 `MTProxima` 与 `MTPdf` 共享；`tools/pdf/app` 承载独立桌面应用 `MTPdf` 的外壳、CLI/Finder 入口与多窗口管理；`linux/proxima` 仅做最小化的类型路由、工具栏联动与外部进程拉起集成。

## Complexity Tracking

无宪章违规项，无需额外复杂度豁免说明。
