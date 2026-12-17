# Tasks: MTProxima 独立设置页面与中英文双语支持（含 MTPdf 同步）

**Input**: Design documents from `/specs/023-qt-settings-i18n/`

**Prerequisites**: [plan.md](./plan.md), [spec.md](./spec.md), [research.md](./research.md), [data-model.md](./data-model.md), [contracts/settings-i18n-contract.md](./contracts/settings-i18n-contract.md), [quickstart.md](./quickstart.md)

**Tests**: 本特性未要求先行编写自动化测试套件，验证以构建检查与 [quickstart.md](./quickstart.md) 端到端场景验收为主。

**语言（宪章《语言与文档规范》）**：任务描述 MUST 使用简体中文；文件路径、符号名、命令可保留英文。

**Organization**: 任务按用户故事（US1、US2、US3）分组，确保每个故事均可独立实现与独立验收。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（涉及不同文件、无未完成前置依赖）
- **[Story]**: 任务所属用户故事（`[US1]`、`[US2]`、`[US3]`）
- 每条任务均包含精确的仓库相对文件路径

---

## Phase 1: Setup（共享基础设施）

**Purpose**: 建立 `common/i18n` 共享国际化模块与设置页目录骨架。

- [x] T001 创建目录结构：`common/i18n/translations`、`linux/proxima/content/pages/settings`
- [x] T002 编写 `common/i18n/CMakeLists.txt`，配置 `Qt6`（`Core`、`Qml`、`LinguistTools`），定义 `MTI18n` 静态库，调用 `qt_add_lrelease` 编译 `translations/proxima_en_US.ts` 为 `.qm` 并通过 `qt_add_resources` 嵌入资源（前缀 `/i18n`）
- [x] T003 更新根目录 `CMakeLists.txt`，在 `add_subdirectory(tools/pdf)` 与 `add_subdirectory(linux/proxima)` 之前添加 `add_subdirectory(common/i18n)`

---

## Phase 2: Foundational（阻塞性核心共享模块）

**Purpose**: 实现跨进程共享语言管理器 `LanguageManager` 并完成双目标链接。

**⚠️ CRITICAL**: 所有用户故事均依赖本阶段完成后方可开展。

- [x] T004 实现共享语言管理器 `common/i18n/language_manager.h` 与 `common/i18n/language_manager.cpp`：通过 `QSettings(QSettings::IniFormat, QSettings::UserScope, "huable", "Proxima")` 读写 `General/language`（`system` / `zh_CN` / `en_US`，缺失或非法回退 `system`），解析系统语言（中文 → `zh_CN`，否则 `en_US`），安装/卸载 `QTranslator`（加载 `:/i18n/proxima_en_US.qm`），支持 `attachEngine(QQmlEngine *)` 调用 `retranslate()`，并通过 `QFileSystemWatcher` + 80ms 防抖监听配置文件与父目录变更
- [x] T005 更新 `linux/proxima/CMakeLists.txt` 与 `tools/pdf/CMakeLists.txt`，为 `MTProxima` 与 `MTPdf` 链接 `MTI18n`

**Checkpoint**: 共享国际化基础设施就绪，各用户故事可独立推进。

---

## Phase 3: User Story 1 - 独立设置页面入口与无损返回 (Priority: P1) 🎯 MVP

**Goal**: 在 `MTProxima` 主窗口标签栏最右侧添加齿轮设置图标，点击后全窗口切换至独立设置页，点击返回后完整保留原有标签页与导航历史。

**Independent Test**: 打开多个标签页并导航后，点击标签栏最右侧齿轮图标进入设置页，再点击“返回”，确认标签页数量、激活标签与浏览历史完整保留。

### Implementation for User Story 1

- [x] T006 [P] [US1] 更新 `linux/proxima/content/pages/files/FilesPage.qml`：新增 `signal openSettingsRequested()`，在 `tabBar` 最右侧添加 26×26 齿轮设置图标按钮（含 `ToolTip` 提示 `qsTr("设置")`），并限制 `tabRow` 右边界避免标签多时遮挡齿轮按钮
- [x] T007 [P] [US1] 创建独立设置页面 `linux/proxima/content/pages/settings/SettingsPage.qml`（顶部栏含“返回”按钮发射 `backRequested()` 与标题 `qsTr("设置")`，预留语言设置主体区域）
- [x] T008 [US1] 更新 `linux/proxima/content/App.qml`：常驻保留 `FilesPage` 实例（进入设置页时隐藏而非销毁），连接 `openSettingsRequested()` 切换显示 `SettingsPage`，连接 `backRequested()` 恢复显示 `FilesPage`

**Checkpoint**: User Story 1（设置页入口与无损返回）可独立验收。

---

## Phase 4: User Story 2 - 语言偏好设置、持久化与即时热切换 (Priority: P1)

**Goal**: 在设置页提供“跟随系统 / 简体中文 / English” 3 选项，持久化保存并立即热刷新 `MTProxima` 全部可见 QML 文案、主窗口标题（`希波万象` / `HUABLE`）、内嵌 `MTPdfCore` 文案及常见 C++ 报错提示。

**Independent Test**: 切换语言为 `English` / `简体中文` / `跟随系统`，验证无需重启即可完成界面文案与窗口标题刷新，且重启应用后偏好保持。

### Implementation for User Story 2

- [x] T009 [US2] 完善 `linux/proxima/content/pages/settings/SettingsPage.qml`：添加语言选择 `ComboBox`（`qsTr("跟随系统")`、固定 `"简体中文"`、固定 `"English"`），选中时调用 `languageManager.setLanguageMode(...)`，并通过 `Connections` 在 `languageChanged()` 后同步保持 `currentIndex` 不被 `retranslate()` 重置
- [x] T010 [US2] 更新 `linux/proxima/main.cpp` 与 `linux/proxima/content/Main.qml`：在 `main.cpp` 中初始化 `LanguageManager`、绑定 `QQmlApplicationEngine`、注册 `languageManager` 上下文属性并同步更新 `applicationDisplayName`；在 `Main.qml` 中将窗口标题绑定为 `qsTr("希波万象")`（英文译为 `HUABLE`）
- [x] T011 [P] [US2] 审查并改造 `linux/proxima/content/sources/navigation_session.cpp`、`linux/proxima/content/sources/file_ops.cpp` 与 `tools/pdf/core/pdf_launcher.cpp`、`tools/pdf/app/pdf_window_manager.cpp` 中的常见面向用户 C++ 报错提示，改用 `QObject::tr(...)` / `QCoreApplication::translate(...)`
- [x] T012 [P] [US2] 扫描 `linux/proxima` 与 `tools/pdf` 所有可见 QML 文案（补全遗漏的 `qsTr(...)` 如硬编码中文），编写完整的英文翻译文件 `common/i18n/translations/proxima_en_US.ts`（覆盖 `Main.qml` 标题 `"希波万象"` → `"HUABLE"`、设置页、文件页、上下文工具栏、内嵌 `MTPdfCore`、独立 `MTPdf` 及常见 C++ 报错提示）
- [x] T013 [US2] 更新 `linux/proxima/content/pages/files/FilesPage.qml` 中的动态文案（如默认“新标签”标题等），确保在 `languageChanged()` / `retranslate()` 后可正确刷新

**Checkpoint**: User Story 2 完成，`MTProxima` 具备完整的中英文双语热切换与持久化能力。

---

## Phase 5: User Story 3 - 独立 `MTPdf` 应用跟随 `MTProxima` 语言设置 (Priority: P2)

**Goal**: 让独立应用 `MTPdf` 读取与 `MTProxima` 共享的语言配置并在修改后同步更新界面语言。

**Independent Test**: 在 `MTProxima` 设置页切换语言时，观察已打开的 `MTPdf` 窗口同步更新界面语言（重启 `MTPdf` 亦保持一致）。

### Implementation for User Story 3

- [x] T014 [US3] 更新 `tools/pdf/app/pdf_window_manager.h` 与 `tools/pdf/app/pdf_window_manager.cpp`，暴露 `QQmlApplicationEngine *engine()` 访问器
- [x] T015 [US3] 更新 `tools/pdf/app/main.cpp`，在创建 `PdfWindowManager` 前初始化 `LanguageManager` 加载共享语言配置，调用 `attachEngine(windowManager.engine())` 与 `startWatching()` 并注册上下文属性，实现 `MTPdf` 启动生效与跨进程同步热刷新

**Checkpoint**: User Story 3 完成，`MTProxima` 与 `MTPdf` 语言体验完全统一。

---

## Phase 6: Polish & 端到端验证

**Purpose**: 跨目标编译验证与截图/日志实测验收。

- [ ] T016 执行 `cmake --preset macos` 与 `cmake --build /Users/Larry/Projects/PROXIMA/proxima/build/macos --config Debug --target MTProxima MTPdf` 验证 `.qm` 资源生成与双目标编译通过，并按 `specs/023-qt-settings-i18n/quickstart.md` 完成端到端验证（含 `MTPdf` 中英文切换截图与日志检查）

---

## Dependencies & Execution Order

### Phase Dependencies

1. **Setup (Phase 1)**: 无前置依赖 — 立即开始。
2. **Foundational (Phase 2)**: 依赖 Setup 完成 — 阻塞所有后续用户故事。
3. **User Story 1 (Phase 3, P1)**、**User Story 2 (Phase 4, P1)** 与 **User Story 3 (Phase 5, P2)**: 均依赖 Phase 2 完成；其中 US2 的 `T009` 依赖 US1 的 `T007`（`SettingsPage.qml`）。
4. **Polish (Phase 6)**: 依赖 US1–US3 全部完成。

---

## Parallel Execution Examples

- **User Story 1 并行组**：`T006`（`FilesPage.qml`）与 `T007`（`SettingsPage.qml`）可同时编写。
- **User Story 2 并行组**：`T011`（C++ 错误文案 `tr` 化）与 `T012`（QML 补全 `qsTr` 与 `proxima_en_US.ts`）可与 `T009`/`T010` 并行推进。

---

## Implementation Strategy

### MVP First（先交付设置页 + 双语热切换）

1. 完成 **Phase 1 (Setup)** 与 **Phase 2 (Foundational)**。
2. 依次完成 **Phase 3 (US1)** 与 **Phase 4 (US2)**，实现 `MTProxima` 设置页与双语热切换核心闭环。
3. 随后完成 **Phase 5 (US3)** 让 `MTPdf` 同步跟随，最后执行 **Phase 6** 构建与端到端验证。
