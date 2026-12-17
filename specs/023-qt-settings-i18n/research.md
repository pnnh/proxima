# 技术调研与决策（Phase 0）：MTProxima 独立设置页面与中英文双语支持（含 MTPdf 同步）

**Feature**: `023-qt-settings-i18n` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

本调研文档汇总 `MTProxima` 设置页、中英文双语热切换及 `MTPdf` 语言同步所需的技术决策、依据与备选方案。所有外部可观察行为均已在用户两轮确认中锁定，无未决 `[NEEDS CLARIFICATION]` 项。

---

## 1. 共享国际化静态库 `MTI18n`（`common/i18n/`）

- **Decision**: 在 `common/i18n/` 目录下新增静态库目标 `MTI18n`（通过根目录 `CMakeLists.txt` 的 `add_subdirectory(common/i18n)` 在 `tools/pdf` 与 `linux/proxima` 之前接入），供 `MTProxima`、`MTPdfCore` 与 `MTPdf` 共同链接。
- **Rationale**:
  - `MTProxima` 与 `MTPdf` 属于两个独立进程但需要共享同一套语言偏好读取、系统语言回退逻辑以及 `.qm` 翻译资源；同时 `tools/pdf`（`MTPdfCore`）中的 C++ 错误提示也需要参与翻译。
  - 将 `MTI18n` 置于 `common/i18n/` 并在根 `CMakeLists.txt` 中前置引入，彻底避免 `tools/pdf` 与 `linux/proxima` 之间产生双向依赖。
- **Alternatives considered**:
  - **在 `linux/proxima` 和 `tools/pdf` 中各写一份 `LanguageManager` 与 `.ts` 文件**：代码与翻译条目重复维护，且容易出现偏好读取路径或映射不一致。

---

## 2. 源语言与 `.ts` / `.qm` 构建嵌入式分发

- **Decision**: 保留现有 `linux/proxima` 与 `tools/pdf` 中 67 处简体中文 `qsTr(...)` 源文不变，统一维护英文翻译文件 `common/i18n/translations/proxima_en_US.ts`（同时覆盖 `MTProxima`、`MTPdfCore`、`MTPdf` 上下文及常见 C++ 报错字符串）。在 `common/i18n/CMakeLists.txt` 中使用 `find_package(Qt6 COMPONENTS LinguistTools REQUIRED)` 与 `qt_add_lrelease` 将 `.ts` 编译为 `.qm`，并通过 `qt_add_resources` 嵌入 `MTI18n` 资源系统（`:/i18n/proxima_en_US.qm`，在初始化时通过 `Q_INIT_RESOURCE` 注册）。
- **Rationale**:
  - 源文为简体中文时，中文模式下无需加载任何额外 `.qm`（卸载英文 `QTranslator` 即可直接呈现全部简体中文原文），英文模式下仅需加载 `proxima_en_US.qm`，改动量最小且不会破坏现有 67 处 `qsTr(...)`。
  - 使用构建期编译并内嵌资源方式，Linux / macOS（`.app` Bundle）/ Windows 三端均无需额外配置外部 `.qm` 文件部署路径。
- **Alternatives considered**:
  - **将所有源码 `qsTr` 改写为英文原文再分别翻译中英文**：需重构全部已有 QML 与 C++ 字符串，风险高且违背最小必要修改原则。
  - **运行期从磁盘目录加载 `.qm`**：跨平台安装路径与 macOS Bundle 目录差异大，容易在打包后丢失翻译文件。

---

## 3. 跨进程共享配置与 `MTPdf` 实时同步

- **Decision**: 使用 `QSettings(QSettings::IniFormat, QSettings::UserScope, QStringLiteral("huable"), QStringLiteral("Proxima"))` 读写语言偏好键 `General/language`（合法值：`system`、`zh_CN`、`en_US`）。在 `LanguageManager` 中通过 `QFileSystemWatcher` 监听该 INI 配置文件及其所在父目录（应对 `QSettings::sync()` 原子替换文件的行为），配合约 `80ms` 防抖定时器触发重载；若当前有效语言变化，则自动重新安装/卸载 `QTranslator` 并调用 `QQmlApplicationEngine::retranslate()`。
- **Rationale**:
  - macOS 下默认的 `QSettings::NativeFormat` 使用 `NSUserDefaults` / `cfprefsd` 按各自 Bundle Identifier（`MTProxima` vs `MTPdf`）隔离存储，无法跨进程直接共享。强制使用 `IniFormat` + 统一的组织名/应用名（`huable` / `Proxima`），可在 Linux / macOS / Windows 三端写入同一份跨进程共享配置文件。
  - `QFileSystemWatcher` + 防抖监听使已打开的 `MTPdf` 独立窗口在 `MTProxima` 修改语言后能实时热刷新；即便极端情况下文件系统事件延迟，重启 `MTPdf` 时仍会从同一 INI 文件读取最新值。
- **Alternatives considered**:
  - **使用 `NativeFormat` 或 SQLite `Library.db` 存偏好**：前者在 macOS 上跨 Bundle 隔离，后者需要引入 SQLite 依赖与跨进程轮询通知，过重。

---

## 4. 热切换生效机制与 `ComboBox` 状态保持

- **Decision**:
  - 切换语言时，`LanguageManager` 安装或移除 `QTranslator`，随后遍历所有已绑定的 `QQmlEngine` 调用 `engine->retranslate()` 并发射 `languageChanged()`。
  - `Main.qml` 窗口标题绑定 `languageManager.effectiveLanguage === "zh_CN" ? qsTr("希波万象") : qsTr("HUABLE")`（或直接通过 `qsTr("希波万象")` 在英文 `.qm` 中译为 `"HUABLE"`），在 `retranslate()` 时自动实时切换。
  - `SettingsPage.qml` 中的语言 `ComboBox` 的 `currentIndex` 不依赖静态索引初始化，而在 `Component.onCompleted` 与 `Connections { target: languageManager; function onLanguageChanged() { ... } }` 中根据 `languageManager.languageMode` 显式同步，防止 `retranslate()` 刷新 `model` 文案时重置选中项。
  - C++ 端 `NavigationSession`、`PdfLauncher`、`PdfWindowManager` 中的常见错误文案改为 `tr(...)` 或 `QCoreApplication::translate(...)`，在下次触发时即呈现新语言。
- **Rationale**:
  - `QQmlApplicationEngine::retranslate()` 是 Qt 6 官方推荐的 QML 无重启热切换机制，可保留当前窗口与所有实例状态。

---

## 5. 设置页无损切换与齿轮入口布局

- **Decision**:
  - 在 `FilesPage.qml` 最上方 `tabBar` 最右侧（`anchors.right: parent.right`）放置 26×26 齿轮设置图标按钮（与左上角 `sidebarToggle` 尺寸与悬停高亮风格一致），使左侧 `tabRow` 的右边界停在齿轮按钮左侧，避免标签多时遮挡齿轮图标；点击发射 `openSettingsRequested()`。
  - 在 `App.qml` 中不再使用会销毁组件的 `Loader` 替换 `FilesPage`，而是保留 `FilesPage` 实例化存活，同时叠放/切换 `SettingsPage`（设置页开启时 `filesPage.visible = false`，关闭设置页点击“返回”时 `filesPage.visible = true`）。
- **Rationale**:
  - 若使用 `Loader` 切换页面会销毁 `FilesPage`，导致所有已打开的多标签页及 `NavigationSession` 历史记录丢失；保持 `FilesPage` 存活可 100% 满足 FR-002 无损返回要求。
- **Alternatives considered**:
  - **在 `FilesPage` 内部用弹窗或新标签实现设置页**：不符合用户明确选择的“选项 1：主窗口内全窗口切换到独立设置页，顶部带返回按钮”。
