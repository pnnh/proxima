# 接口与交互契约（Phase 1）：MTProxima 独立设置页面与中英文双语支持（含 MTPdf 同步）

**Feature**: `023-qt-settings-i18n` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

---

## 1. `LanguageManager` C++ / QML 契约（`common/i18n` / `MTI18n`）

注册为 QML 根上下文属性 `languageManager`，同时向 `MTProxima` 与 `MTPdf` 提供统一语言管理能力。

- **属性**：
  - `Q_PROPERTY(QString languageMode READ languageMode WRITE setLanguageMode NOTIFY languageChanged)` — 当前配置模式（`"system"` | `"zh_CN"` | `"en_US"`）。
  - `Q_PROPERTY(QString effectiveLanguage READ effectiveLanguage NOTIFY languageChanged)` — 当前实际生效语言（`"zh_CN"` | `"en_US"`）。
- **方法**：
  - `Q_INVOKABLE void setLanguageMode(const QString &mode)`：校验并持久化写入共享 `QSettings`（`IniFormat`，`huable` / `Proxima`），立即重算 `effectiveLanguage`、切换 `QTranslator`、对已注册 `QQmlEngine` 调用 `retranslate()` 并发射 `languageChanged()`。
  - `void attachEngine(QQmlEngine *engine)`：绑定需要热刷新的 QML 引擎（`QPointer<QQmlEngine>` 安全持有）。
  - `void startWatching()`：开启对共享 INI 配置文件及父目录的 `QFileSystemWatcher` 监听（80ms 防抖），供独立进程（如 `MTPdf`）感知 `MTProxima` 的配置变更并自动热刷新。
- **信号**：
  - `void languageChanged()`：当 `languageMode` 或 `effectiveLanguage` 变化、或外部配置同步更新生效后发射。

---

## 2. `MTProxima` 设置页与入口交互契约

### 2.1 `FilesPage.qml`（标签栏齿轮入口）
- 在 `tabBar` 最右侧放置 26×26 齿轮设置图标按钮（固定右对齐，不被左侧标签行挤压或遮挡）。
- 新增信号 `signal openSettingsRequested()`，点击齿轮图标时发射。

### 2.2 `App.qml`（无损全窗口切换）
- 常驻保留 `FilesPage` 实例，连接 `onOpenSettingsRequested` 将视图切换至 `SettingsPage`（隐藏 `FilesPage` 但不销毁）。
- 接收 `SettingsPage` 的 `backRequested()` 信号后恢复显示 `FilesPage`，保证原有标签页与导航历史 100% 保留。

### 2.3 `SettingsPage.qml`（独立设置页面）
- 顶部导航栏：左侧提供“返回”按钮（点击发射 `backRequested()`），旁侧显示页面标题（`qsTr("设置")`）。
- 主体语言设置区：提供 `ComboBox`，包含且仅包含以下 3 项：
  1. `mode: "system"` — 显示文案 `qsTr("跟随系统")`（英文下自动译为 `"Follow System"`）
  2. `mode: "zh_CN"` — 固定母语显示 `"简体中文"`（不随英文翻译变化）
  3. `mode: "en_US"` — 固定母语显示 `"English"`（不随中文翻译变化）
- 选中任一项即调用 `languageManager.setLanguageMode(mode)` 立即生效；在 `languageChanged` 触发 `retranslate()` 时保持 `ComboBox.currentIndex` 与 `languageManager.languageMode` 一致。

---

## 3. 窗口标题与翻译覆盖契约

- **主窗口标题（`Main.qml`）**：
  - 绑定 `qsTr("希波万象")`（并确保 `languageManager.effectiveLanguage` 变更或 `retranslate()` 后刷新为中文 `"希波万象"` / 英文 `"HUABLE"`）。
  - `main.cpp` 中 `app.setApplicationDisplayName` 与之保持一致。
- **翻译覆盖范围（`common/i18n/translations/proxima_en_US.ts`）**：
  - `MTProxima` 全部可见 QML 文案（`Main.qml`、`App.qml`、`FilesPage.qml`、`FilesDetail.qml`、`ContextualCommandBar.qml`、`FileInfoPane.qml`、`ImagePreviewPane.qml`、`TextPreviewPane.qml`、`WebPane.qml`、`SettingsPage.qml` 等）。
  - `MTPdfCore` 与 `MTPdf` 全部可见 QML 文案（`PdfViewer.qml`、`PdfToolBar.qml`、`PdfMainWindow.qml`）。
  - `MTProxima` 与 `MTPdf` / `MTPdfCore` 中的常见 C++ 报错提示（`NavigationSession`、`PdfLauncher`、`PdfWindowManager` 等，使用 `tr(...)` / `QCoreApplication::translate(...)`）。

---

## 4. `MTPdf` 独立应用同步契约

- `MTPdf` 在 `main.cpp` 中实例化 `LanguageManager`，在创建 `PdfWindowManager` 前加载共享配置并安装翻译器，随后调用 `attachEngine(...)` 与 `startWatching()`。
- 当 `MTProxima` 修改语言写入共享 INI 文件后：
  - 已打开的 `MTPdf` 窗口通过 `QFileSystemWatcher` 监听触发 `retranslate()` 同步热更新（`PdfToolBar`、空状态提示、窗口内错误提示及 `FileDialog` 文案）；
  - 重启 `MTPdf` 时直接读取共享 INI 最新配置生效。
