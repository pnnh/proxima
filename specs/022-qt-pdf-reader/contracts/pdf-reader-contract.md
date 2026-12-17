# 接口与交互契约（Phase 1）：轻量级 Qt PDF 阅读器（MTPdf）与主窗口内嵌预览

**Feature**: `022-qt-pdf-reader` | **Date**: 2026-12-16 | **Spec**: [spec.md](./spec.md)

---

## 1. `MTPdfCore` QML 模块契约（URI: `MTPdf` 1.0）

由 `tools/pdf` 提供并编译为静态 QML 模块，供 `MTProxima` 与 `MTPdf` 共同导入（`import MTPdf 1.0`）。

### 1.1 `PdfViewer.qml`（核心 PDF 阅读视图）
- **输入属性**：
  - `source: url` — 待加载的本地 PDF 文件 URL（`file://...`）。
  - `zoomFactor: real` — 当前缩放比例，默认 `1.0`（范围 `0.25` ~ `4.0`）。
- **只读状态属性**：
  - `status: int` — 映射底层 `PdfDocument.status`（`Null` / `Loading` / `Ready` / `Error`）。
  - `errorString: string` — 加载失败时的可读错误描述。
  - `hasDocument: bool` — 当前是否已成功加载有效 PDF。
- **方法**：
  - `zoomIn()`：按 `* 1.25` 放大，上限 `4.0`。
  - `zoomOut()`：按 `/ 1.25` 缩小，下限 `0.25`。
- **信号**：
  - `loadFailed(string message)`：当文档打开或解析失败时触发。

### 1.2 `PdfPreviewPane.qml`（`MTProxima` 内嵌预览适配器）
- **输入属性**：
  - `navigationSession: var` — 绑定 `MTProxima` 的 `NavigationSession` 实例，读取 `navigationSession.pdfUrl`。
- **方法**：
  - `zoomIn()` / `zoomOut()`：转发调用内部 `PdfViewer`。
- **错误联动**：
  - 当内部 `PdfViewer` 触发 `loadFailed(message)` 时，调用 `navigationSession.reportError(message)` 在主窗口呈现错误提示，不白屏崩溃。

### 1.3 `PdfToolBar.qml`（早期统一工具栏组件）
- **职责**：为 `MTPdf` 独立窗口提供与 `MTProxima` 内嵌模式一致的早期工具栏操作（“缩小”、“放大”）。
- **接口**：
  - `viewer: var` — 关联的 `PdfViewer` 实例，直接联动 `zoomOut()` 与 `zoomIn()`。

---

## 2. `MTProxima` 主窗口集成契约

### 2.1 `NavigationSession`（C++）
- `classifyLocalMode(path)`：扩展名 `.pdf`（大小写不敏感）返回 `"pdfPreview"`。
- `loadPreviewPayload(path, mode)`：当 `mode == "pdfPreview"` 时，设置 `m_pdfUrl = QUrl::fromLocalFile(info.absoluteFilePath())`。
- 新增 `Q_PROPERTY(QUrl pdfUrl READ pdfUrl NOTIFY previewPayloadChanged)`。

### 2.2 `ContextualCommandBar.qml`
- 新增 `profile === "pdfPreview"` 分支：
  - `labelForProfile("pdfPreview")` 返回 `qsTr("PDF")`。
  - 左侧操作按钮（与 `imagePreview` 风格一致）：
    - `ToolButton { text: qsTr("缩小"); onClicked: if (host) host.cmdPdfZoomOut() }`
    - `ToolButton { text: qsTr("放大"); onClicked: if (host) host.cmdPdfZoomIn() }`
  - 右侧操作按钮（位于 `Item { Layout.fillWidth: true }` 弹性占位之后）：
    - 图标按钮（附带 `ToolTip.text: qsTr("在独立窗口中打开")`），点击调用 `host.cmdPdfOpenExternal()`。

### 2.3 `FilesPage.qml`
- `commandBarProfile`：将 `"pdfPreview"` 纳入有效 profile 列表。
- `syncActiveToUi()`：当 `activeSession.localMode === "pdfPreview"` 时加载 `pdfPreviewComponent`（内含 `PdfPreviewPane`）。
- 命令方法：
  - `cmdPdfZoomIn()` → 调用 `myLoader.item.zoomIn()`
  - `cmdPdfZoomOut()` → 调用 `myLoader.item.zoomOut()`
  - `cmdPdfOpenExternal()` → 调用 `PdfLauncher`（C++ 上下文对象）打开 `activeSession.currentPath`；若返回失败则调用 `activeSession.reportError(errorMessage)`。

---

## 3. 外部进程启动契约（`PdfLauncher`）

- **方法**：`Q_INVOKABLE bool openExternal(const QString &filePath, QString *errorOut = nullptr)`（或同时提供信号/返回值供 QML 判断并回传错误信息）。
- **前置校验**：校验 `filePath` 非空且对应本地文件存在。
- **可执行文件解析优先级**：
  1. 与当前 `MTProxima` 可执行文件同目录（Windows 为 `MTPdf.exe`，Linux 为 `MTPdf`，macOS 为同级 `MTPdf.app/Contents/MacOS/MTPdf` 或相邻构建目录 `MTPdf.app/Contents/MacOS/MTPdf`）。
  2. 编译期注入宏 `MTPDF_BUILD_EXECUTABLE`（Cmake `$<TARGET_FILE:MTPdf>`）。
- **启动方式**：`QProcess::startDetached(executable, { absoluteFilePath })`。
- **失败语义**：若未找到可执行文件或 `startDetached` 返回 `false`，返回 `false` 并填充可读错误信息，由 `NavigationSession::reportError` 呈现给用户。

---

## 4. `MTPdf` 独立应用 CLI 与系统事件契约

- **CLI 调用格式**：
  - `MTPdf`（无位置参数）：打开空状态独立窗口，窗口中央显示“点击打开 PDF 文件”引导按钮，点击弹出 `FileDialog`（过滤器 `PDF 文件 (*.pdf)`），选中后加载显示。
  - `MTPdf <file_path>`（1 个位置参数）：直接打开独立窗口并加载 `<file_path>`。若文件不存在/无权限/损坏，窗口保持存活并在界面提示错误。
- **macOS Finder 集成**：
  - `Info.plist` 声明 `CFBundleDocumentTypes` 支持 `com.adobe.pdf` / `.pdf`。
  - 拦截 `QEvent::FileOpen`，获取系统传入文件路径并调用窗口管理器打开**新的独立窗口**加载该文件，不替换已有文档窗口。
- **早期工具栏一致性**：
  - 独立窗口顶部工具栏仅提供“缩小”、“放大”按钮，与内嵌模式功能保持一致。
