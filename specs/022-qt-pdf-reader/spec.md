# Feature Specification: 轻量级 Qt PDF 阅读器（MTPdf）与主窗口内嵌预览

**Feature Branch**: `022-qt-pdf-reader`

**Created**: 2026-12-16

**Status**: Draft

**Input**: User description: "在 tools/pdf 目录添加一个新的轻量级 Qt PDF 阅读器应用 MTPdf，通过 add_subdirectory 添加到根目录 CMakeLists.txt，支持 Linux/macOS/Windows 三端；基于 Qt 官方自带的 PDF 组件实现纯阅读器（不涉及编辑或批注），支持与 MTProxima 主窗口共享核心代码；支持内嵌在 MTProxima 主窗口预览（类似图片/文本预览）并与顶部上下文工具栏联动实现放大和缩小，同时在工具栏右侧提供图标按钮支持拉起独立外部进程在新窗口打开；MTPdf 独立运行时早期工具栏与内嵌模式一致，无参数直接打开时窗口中央提示用户点击打开选择 PDF 文件，命令行传参或 macOS Finder 打开时直接加载显示 PDF 内容，重复打开新文件时新开独立窗口。"

**语言（宪章《语言与文档规范》）**：用户故事、验收场景、功能需求、成功标准等说明性文字 MUST 使用简体中文；类名、路径、协议等技术标识可保留英文。

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 主窗口内嵌 PDF 预览与上下文工具栏缩放 (Priority: P1)

用户在 `MTProxima` 主窗口中浏览文件时，双击或通过地址栏打开本地 `.pdf` 文件，无需离开主窗口即可在预览区域直接查看 PDF 页面内容；同时顶部上下文工具栏自动切换为 PDF 模式，提供“放大”和“缩小”操作并与预览画面联动。

**Why this priority**: 内嵌预览是资源管理器高频核心场景，且其核心视图组件将被独立窗口复用，是整个特性的 MVP 基础。

**Independent Test**: 在 `MTProxima` 主窗口中打开任意有效本地 `.pdf` 文件，验证主窗口预览区渲染出 PDF 内容，且点击顶部上下文工具栏的“放大”和“缩小”按钮可实时缩放页面。

**Acceptance Scenarios**:

1. **Given** 用户处于 `MTProxima` 文件列表视图，**When** 用户双击一个本地 `.pdf` 文件（或通过地址栏输入本地 `.pdf` 路径），**Then** 主窗口预览区域直接加载并渲染该 PDF 文件的页面内容。
2. **Given** 主窗口正在内嵌预览一个 PDF 文件，**When** 用户查看主窗口顶部上下文工具栏，**Then** 工具栏处于 PDF 模式并显示“放大”和“缩小”操作按钮。
3. **Given** 主窗口正在内嵌预览一个 PDF 文件，**When** 用户点击上下文工具栏的“放大”或“缩小”按钮，**Then** 内嵌 PDF 预览画面的缩放比例随之增大或减小。

---

### User Story 2 - 独立运行 `MTPdf` 应用与空状态/启动传参 (Priority: P2)

用户可以将 `MTPdf` 作为独立的桌面应用程序在 Linux、macOS 或 Windows 上运行。直接双击应用（无参数启动）时，窗口中央提示用户点击打开并选择 PDF 文件；通过命令行传入 PDF 文件路径或在 macOS Finder 中通过“打开方式”/双击关联文件启动时，直接加载并显示该 PDF 内容；再次打开新文件时新开一个独立窗口。

**Why this priority**: `MTPdf` 作为独立可运行的 Qt 应用，既能独立承担轻量级 PDF 阅读器职责，又为后续独立窗口演进完整菜单栏和工具栏奠定架构边界。

**Independent Test**: 分别以无参数、带命令行参数以及 macOS Finder 打开方式启动 `MTPdf`，验证空状态引导选文件、直接加载指定 PDF、工具栏缩放以及多文件打开时新开独立窗口的行为。

**Acceptance Scenarios**:

1. **Given** 用户直接双击应用图标（未传入任何文件参数）启动 `MTPdf`，**When** 独立窗口打开，**Then** 窗口中央显示引导提示，允许用户点击后通过文件选择框选择本地 `.pdf` 文件并加载显示内容。
2. **Given** 用户在命令行中传入本地 `.pdf` 文件路径启动 `MTPdf`，**When** 应用启动完成，**Then** 跳过空状态引导，直接加载并显示该 PDF 文件的内容。
3. **Given** 用户在 macOS 下通过 Finder 打开 `.pdf` 文件（如双击关联文件或通过“打开方式”选择 `MTPdf`），**When** 系统将文件事件投递给 `MTPdf`，**Then** `MTPdf` 直接加载并显示该 PDF 文件内容。
4. **Given** `MTPdf` 已经打开一个窗口显示某份 PDF，**When** 用户通过 Finder 或命令行再次请求打开另一份 PDF 文件，**Then** 新开一个独立窗口显示新文件，原有窗口保持不变。
5. **Given** `MTPdf` 正在独立窗口显示 PDF 文件，**When** 用户使用顶部工具栏，**Then** 早期版本的工具栏包含与内嵌模式一致的“放大”和“缩小”操作（不包含“在独立窗口中打开”按钮）并可正常联动。

---

### User Story 3 - 从主窗口内嵌预览一键在独立窗口打开 (Priority: P3)

用户在 `MTProxima` 主窗口内嵌预览 PDF 文件时，可以通过顶部上下文工具栏右侧的图标按钮，一键拉起独立的 `MTPdf` 外部进程并在新窗口中打开当前正在预览的 PDF 文件，且关闭主窗口不会影响已打开的独立阅读器窗口。

**Why this priority**: 打通“主窗口轻量预览”到“独立窗口专注阅读”的无缝切换闭环，同时保持两者的进程隔离与生命周期独立。

**Independent Test**: 在 `MTProxima` 内嵌预览某 PDF 时点击上下文工具栏右侧图标，验证外部 `MTPdf` 进程被启动并加载同一份 PDF；再次点击或在主窗口打开另一份 PDF 后点击，验证会新开独立窗口；关闭 `MTProxima` 后独立窗口仍继续运行。

**Acceptance Scenarios**:

1. **Given** 主窗口正在内嵌预览一个有效的本地 PDF 文件，**When** 用户查看顶部上下文工具栏右侧，**Then** 可见一个用于“在独立窗口中打开”的图标按钮。
2. **Given** 主窗口正在内嵌预览一个 PDF 文件，**When** 用户点击该图标按钮，**Then** 系统启动独立的 `MTPdf` 外部进程并直接加载当前 PDF 文件；主窗口内嵌预览与新开独立窗口互不阻塞。
3. **Given** 已通过该按钮打开了一个独立 `MTPdf` 窗口，**When** 用户在主窗口切换另一份 PDF 并再次点击该按钮（或重复点击），**Then** 新开一个独立的 `MTPdf` 窗口显示对应文件，同时关闭 `MTProxima` 主窗口不会导致已打开的 `MTPdf` 窗口关闭。

---

### Edge Cases

- 当命令行参数传入的文件路径不存在、无读取权限或不是有效的 PDF 文件时，应用不应崩溃，应在界面中给出清晰的错误提示（独立模式可回到空状态提示或保留错误提示）。
- 当 PDF 文件本身损坏或无法正常解析时，内嵌模式与独立模式均应优雅报错并保持界面可响应，不得出现无提示白屏或程序闪退。
- 当 PDF 文件路径包含中文字符、空格或特殊路径分隔符时，内嵌加载、命令行传参、Finder 文件事件以及从 `MTProxima` 传参拉起 `MTPdf` 均能正确解析路径并加载。
- 当用户在 `MTProxima` 中点击“在独立窗口中打开”但外部 `MTPdf` 可执行文件不存在或启动失败时，主窗口应给出可感知的错误提示而不崩溃。

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 系统 MUST 在 `tools/pdf` 目录下新增轻量级 PDF 阅读器模块与独立应用 `MTPdf`，并通过根目录 `CMakeLists.txt` 的 `add_subdirectory` 纳入构建体系，支持 Linux、macOS 和 Windows 三端构建。
- **FR-002**: 系统 MUST 采用 Qt 官方自带的 PDF 组件（`Qt6::Pdf` / `Qt6::PdfQuick`）实现纯阅读器能力，不包含 PDF 编辑或批注功能；核心 PDF 阅读视图与控制能力 MUST 由 `MTPdf` 与 `MTProxima` 共享。
- **FR-003**: `MTProxima` 主窗口 MUST 支持识别本地 `.pdf` 文件，并在主窗口预览区域内嵌加载和渲染 PDF 内容，交互方式与现有图片/文本预览一致。
- **FR-004**: `MTProxima` 主窗口顶部上下文工具栏在 PDF 预览模式下 MUST 切换为对应的 PDF 工具栏，提供“放大”和“缩小”操作并与内嵌预览视图联动。
- **FR-005**: `MTProxima` PDF 上下文工具栏右侧 MUST 提供一个图标按钮；点击该按钮时，以独立外部进程方式启动 `MTPdf` 并传入当前 PDF 文件路径进行加载。
- **FR-006**: `MTPdf` MUST 支持作为独立 Qt 桌面应用运行；早期版本工具栏与内嵌模式保持一致（提供“放大”和“缩小”功能，不包含内嵌专属的“在独立窗口中打开”图标）。
- **FR-007**: 无文件参数启动 `MTPdf` 时，窗口中央 MUST 显示引导提示，用户点击后可打开本地文件选择对话框选择 `.pdf` 文件并加载显示。
- **FR-008**: 通过命令行参数传入本地 `.pdf` 文件路径启动 `MTPdf` 时，应用 MUST 直接加载并显示该 PDF 文件内容。
- **FR-009**: macOS 环境下，`MTPdf` MUST 声明 PDF 文档类型关联并处理 Finder 文件打开事件（如双击关联 PDF 文件、“打开方式”选择或拖至应用图标打开），直接加载对应 PDF 文件。
- **FR-010**: 当用户连续或重复打开多个 PDF 文件（包括在 macOS Finder 中再次打开文件，或从 `MTProxima` 多次点击“在独立窗口中打开”）时，`MTPdf` MUST 新开一个独立窗口显示新文件，而不覆盖已打开的窗口。
- **FR-011**: 对于不存在、无读取权限、格式损坏或启动外部进程失败等异常情况，内嵌模式与独立模式均 MUST 优雅处理并向用户呈现明确错误提示。

### Key Entities

- **PDF 文档视图状态**: 表示当前正在阅读的 PDF 文档状态，包括本地文件路径、加载状态（未加载/加载中/就绪/错误）、当前缩放比例、错误描述信息。
- **应用启动上下文**: 表示 `MTPdf` 或预览视图的运行上下文，区分内嵌模式与独立窗口模式，以及独立模式下的初始输入来源（无参数空状态、命令行参数、macOS 系统文件打开事件）。

### Out of Scope

- PDF 编辑、批注绘制、签名、表单填写及写回保存功能（定位为纯阅读器）。
- 独立窗口的完整菜单栏、目录大纲侧边栏、缩略图导航、全文搜索、打印与书签等高级功能（留待后续迭代逐步扩展）。

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 在 Linux、macOS、Windows 三端通过根 CMake 配置构建后，均能同时成功生成 `MTProxima` 与独立的 `MTPdf` 应用产物。
- **SC-002**: 在 `MTProxima` 主窗口中打开本地 `.pdf` 文件时，100% 在主窗口内嵌区域正确渲染页面，且点击顶部工具栏“放大”/“缩小”按钮能即时改变页面显示比例。
- **SC-003**: 点击主窗口 PDF 工具栏右侧图标后，独立 `MTPdf` 窗口能够成功拉起并加载同一份 PDF 文件；关闭 `MTProxima` 后独立窗口保持存活。
- **SC-004**: 无参数启动 `MTPdf` 时 100% 展示中央引导界面并可通过文件选择器成功打开 PDF；命令行传参及 macOS Finder 打开方式均能跳过引导直接渲染目标 PDF，且打开第二份文件时产生第二个独立窗口。
- **SC-005**: 面对损坏、不存在或无权限的 PDF 文件，主窗口和独立应用均不崩溃，并在界面内给出错误提示。

## Assumptions

- 各目标平台开发环境中已安装包含官方 Qt PDF 组件（`Qt6::Pdf` / `Qt6::PdfQuick`）的 Qt 6 SDK（用户已明确确认本机已安装）。
- `MTProxima` 现有本地文件预览体系基于 `NavigationSession`、`FilesPage.qml` 与 `ContextualCommandBar.qml` 实现（已由当前仓库源码证实）。
- 项目根目录 [LICENSE](file:///Users/Larry/Projects/PROXIMA/proxima/LICENSE) 为 AGPLv3，与 Qt 6 官方 PDF 模块的开源许可证（LGPLv3 / GPLv3）兼容。
