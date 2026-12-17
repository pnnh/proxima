# Implementation Plan: MTProxima 独立设置页面与中英文双语支持（含 MTPdf 同步）

**Branch**: `023-qt-settings-i18n` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/023-qt-settings-i18n/spec.md`

## Summary

为 `MTProxima` 新增独立设置页面入口（标签栏最右侧齿轮图标）与中英文双语实时热切换能力，并让独立应用 `MTPdf` 共享并同步跟随该语言设置。技术上在 `common/i18n/` 新增共享静态库 `MTI18n`（集成 `LanguageManager` 与通过 `Qt6::LinguistTools` 编译内嵌的 `proxima_en_US.qm` 资源），使用跨进程一致的 `QSettings(IniFormat, "huable", "Proxima")` 持久化 `system` / `zh_CN` / `en_US` 偏好；切换时通过 `QTranslator` + `QQmlApplicationEngine::retranslate()` 立即热刷新 `MTProxima`（含主窗口标题 `希波万象` / `HUABLE`、全部可见 QML、内嵌 `MTPdfCore` 及常见 C++ 报错），并通过 `QFileSystemWatcher` 监听共享 INI 配置文件实现 `MTPdf` 同步热更新。

## Technical Context

**Language/Version**: C++23 + QML（Qt 6，当前 macOS 环境为 Qt 6.12.0，CMake 最低要求 3.29）  
**Primary Dependencies**: `Qt6::Core`、`Qt6::Gui`、`Qt6::Qml`、`Qt6::Quick`、`Qt6::QuickControls2`、`Qt6::LinguistTools`（无需新增 vcpkg 依赖）  
**Storage**: 跨平台 INI 配置文件（`QSettings::IniFormat`，Organization `"huable"`，Application `"Proxima"`，键 `General/language`）  
**Testing**: CMake 三端构建验证 + [quickstart.md](./quickstart.md) 端到端场景与截图/日志验收  
**Target Platform**: Linux、macOS、Windows 三端桌面平台（`MTProxima` 与 `MTPdf`）  
**Project Type**: 跨应用共享国际化静态库（`MTI18n`）+ `MTProxima` 设置页与双语集成 + `MTPdf` 语言跟随同步  
**Performance Goals**: 切换语言后 QML 热刷新即时响应（< 1 秒），配置文件监听采用 80ms 防抖避免重复重译  
**Constraints**: 仅支持简体中文与英文（默认跟随系统，非中文回退英文）；进入/退出设置页不得销毁 `FilesPage` 多标签与导航历史；`MTPdf` 不另设独立设置页  
**Scale/Scope**: 新增 `common/i18n/`（`MTI18n` + `proxima_en_US.ts`）与 `SettingsPage.qml`；最小化修改根 `CMakeLists.txt`、`linux/proxima/`（`App.qml`、`Main.qml`、`FilesPage.qml`、`main.cpp`、C++ 报错点）与 `tools/pdf/`（`CMakeLists.txt`、`app/main.cpp`、`pdf_launcher.cpp`、`pdf_window_manager.cpp`）

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

### 原则 I–VI 逐条核对（Pre-Design & Post-Design）

| 宪章条款 | 核对结果 | 说明 |
| :--- | :---: | :--- |
| **I. 显式需求是唯一授权范围** | ✅ 通过 | 严格覆盖 `spec.md` FR-001 ~ FR-010 与用户两轮确认的全部要求，未新增其他语种或非语言设置项 |
| **II. 未决策不得默认，Assumption 不得充当决策** | ✅ 通过 | 设置页全窗口切换、3 语言选项、立即生效、翻译覆盖范围、主窗口标题（`希波万象` / `HUABLE`）及 `MTPdf` 同步均已由用户明确选定；齿轮图标尺寸（26×26）沿用 [FilesPage.qml](file:///Users/Larry/Projects/PROXIMA/proxima/linux/proxima/content/pages/files/FilesPage.qml#L355-L356) 既有工具按钮规格 |
| **III. 推荐不是批准** | ✅ 通过 | 仅写入用户明确确认的选项 1 |
| **IV. 内部细节低摩擦，外部行为高控制** | ✅ 通过 | 以下纯内部实现细节由 Agent 自主决定并单行记录：`MTI18n` 静态库命名、`LanguageManager` 类设计、`IniFormat` 组织/应用标识 `"huable"/"Proxima"` 及 80ms 文件监听防抖间隔 |
| **V. 最小必要修改与实施边界** | ✅ 通过 | 不修改不相关模块与历史 `003-multi-language-support` 产物，仅调整 `common/i18n/`、`linux/proxima/`、`tools/pdf/` 及根 `CMakeLists.txt` |
| **VI. 预授权质量基线不得发明产品语义** | ✅ 通过 | 为共享配置文件缺失/损坏/非法值提供安全回退至 `system` 的容错逻辑，不改变其他模块错误语义 |

### 判定程序 (a)–(e) 核查

- **(a) 外部可观察行为**：齿轮入口、无损返回、3 语言选项母语展示、热切换、主窗口标题与 `MTPdf` 同步均已锁定，无未决项。
- **(b) 公共契约/数据模型/权限**：契约与实体已固化于 [settings-i18n-contract.md](./contracts/settings-i18n-contract.md) 与 [data-model.md](./data-model.md)。
- **(c) 安全/隐私/认证**：仅本地读写语言枚举值，不涉及敏感数据或网络通信。
- **(d) 依赖/部署/运维**：仅使用本机已确认具备的 Qt 官方 `Qt6::LinguistTools`，`.qm` 内嵌资源，无外部部署变更。
- **(e) 成本/性能量级**：单文件 `.qm` 加载与事件驱动监听，无常驻轮询开销。

**结论**：Pre-Design 与 Post-Design 门禁均 **PASSED**，无 `[NEEDS CLARIFICATION]` 残留。

## Project Structure

### Documentation (this feature)

```text
specs/023-qt-settings-i18n/
├── plan.md                              # 本文件（/speckit-plan 产物）
├── research.md                          # Phase 0 技术调研与决策
├── data-model.md                        # Phase 1 运行时与配置数据模型
├── quickstart.md                        # Phase 1 端到端验证指南
├── contracts/
│   └── settings-i18n-contract.md        # Phase 1 接口与交互契约
├── checklists/
│   └── requirements.md                  # 规范质量检查清单
└── spec.md                              # 功能规范
```

### Source Code (repository root)

```text
CMakeLists.txt                                      # 在 tools/pdf 与 linux/proxima 之前添加 add_subdirectory(common/i18n)

common/i18n/
├── CMakeLists.txt                                  # 定义 MTI18n 静态库，调用 qt_add_lrelease 编译 .ts 并以资源嵌入 .qm
├── language_manager.h / language_manager.cpp       # 读写共享 INI 配置、解析系统语言、切换 QTranslator、retranslate 与文件监听
└── translations/
    └── proxima_en_US.ts                            # 简体中文源文 -> 英文翻译文件（覆盖 MTProxima、MTPdfCore、MTPdf）

linux/proxima/
├── CMakeLists.txt                                  # 链接 MTI18n
├── main.cpp                                        # 初始化 LanguageManager，attachEngine，暴露 languageManager 上下文属性
├── content/
│   ├── Main.qml                                    # 窗口标题绑定双语（希波万象 / HUABLE）
│   ├── App.qml                                     # 常驻保留 FilesPage，切换显示 SettingsPage（无损返回）
│   ├── pages/
│   │   ├── files/FilesPage.qml                     # tabBar 最右侧新增齿轮设置图标按钮，发射 openSettingsRequested()
│   │   └── settings/SettingsPage.qml               # 独立设置页面（返回按钮 + 3 语言选项 ComboBox）
│   └── sources/navigation_session.cpp              # 常见 C++ 报错文本改为 tr(...) 接入翻译

tools/pdf/
├── CMakeLists.txt                                  # MTPdfCore / MTPdf 链接 MTI18n
├── core/pdf_launcher.cpp                           # 常见 C++ 报错文本改为 tr(...)
└── app/
    ├── main.cpp                                    # 初始化 LanguageManager，attachEngine 与 startWatching，注册上下文属性
    └── pdf_window_manager.cpp                      # 常见 C++ 报错文本改为 tr(...)
```

**Structure Decision**: 将国际化核心与 `.ts`/`.qm` 资源收敛至 `common/i18n`（`MTI18n`），作为底层共享静态库被 `tools/pdf` 与 `linux/proxima` 共同链接；`SettingsPage.qml` 仅存在于 `MTProxima`，`MTPdf` 通过共享 INI 文件监听实现同步跟随。

## Complexity Tracking

无宪章违规项，无需额外复杂度豁免说明。
