# 技术实现计划：独立取词翻译窗口（MTTranslate）

**Branch**: `025-translate-popup-window` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/025-translate-popup-window/spec.md`

## Summary

在 `tools/translator` 新增独立轻量级 Qt Quick 桌面取词翻译窗口应用 `MTTranslate`（以及核心静态库 `MTTranslateCore` 与测试目标 `mttranslate_tests`）。`MTTranslate` 默认保持竖向单窗口（`320×440`，可调整大小），支持 **自由置顶拖动（Pinned）**、**跟随鼠标不抢占焦点（FollowMouse）** 与 **主窗口左右等高吸附（DockLeft / DockRight）**；通过 `QNetworkAccessManager` 调用 `services/translator`（024，`http://127.0.0.1:18900`）的 `/health` 与 `/v1/lookup` 完成中英双向查词与防乱序渲染；通过内置 `QTcpServer`（默认 `127.0.0.1:18901`）暴露轻量 HTTP/1.1 + JSON 本地控制通道接收外部查词、`anchorRect` 与显隐指令；并接入 `common/i18n`（`MTI18n` / `LanguageManager`）实现双语实时同步。

## Technical Context

**Language/Version**: C++23 / QML (Qt 6)  
**Primary Dependencies**: Qt6 (`Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`, `Network`, `Test`)、`MTI18n`（`common/i18n`）  
**Storage**: 复用 `MTI18n` 共享 INI 语言配置（无独立本地数据库或词典文件存储）  
**Testing**: CTest + `Qt6::Test`（无头单元测试覆盖几何定位、控制 HTTP 接口、查词客户端与防乱序、Wayland 降级标志）  
**Target Platform**: macOS、Windows、Linux X11（Linux Wayland 下提供全局定位降级提示并保留手动查词与置顶拖动）  
**Project Type**: 跨平台独立桌面 GUI 应用（`desktop-app`）+ 静态核心库  
**Performance Goals**: 本地回环查词渲染与定位响应 < 300ms  
**Constraints**: 单窗口竖向布局（高大于宽）；`FollowMouse` 被动弹出不抢占原应用焦点；高频查词防乱序覆盖；严禁引入 `WebEngineView` 或特性 3 内容区取词逻辑  
**Scale/Scope**: 1 个静态库 `MTTranslateCore` + 1 个独立可执行应用 `MTTranslate` + 1 个测试目标 `mttranslate_tests`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. 代码简洁与职责边界**: `MTTranslateCore` 仅包含几何计算、HTTP 客户端、控制接收端与控制器 4 个单职责组件；QML 仅负责单窗口 UI 渲染与系统拖动/缩放交互；未引入任何多余抽象层。**通过**。
- **II. 本地构建与可测试性**: 通过 `MTTranslateCore` 与 `mttranslate_tests` 实现全量核心逻辑无头 CTest 验证，无需人工点击或桌面会话即可完成回归。**通过**。
- **III. 增量演进与现有架构复用**: 复用 `tools/pdf` 的 `Qt6` + `MACOSX_BUNDLE` + `MTI18n` 工程范式，直接消费 `services/translator`（024）既有 HTTP 契约，不重复造轮子。**通过**。
- **IV. 严格范围控制（Scope Control）**: 严守特性 2 边界，绝不实现 `MTProxima`/`MTPdf` 内容区悬停取词（留待特性 3 `026`）、图片 OCR、`.mdd` 解析或 `services/magnetic` 对接。**通过**。
- **V. 文档与代码一致**: `spec.md` 与 `024` 契约已对齐（`/health`、`text` + `cursorOffset`）；所有规划文档全部使用简体中文编写。**通过**。
- **VI. 隐私与安全边界**: 本地控制端口与后端查词请求严格限定 `127.0.0.1` 回环地址，不监听公网网卡，不记录敏感数据。**通过**。

**判定程序门禁**：逐条核对本计划中的所有设计选择（默认控制端口 `18901`、与 `024` 对齐的后端地址 `http://127.0.0.1:18900`、默认窗口尺寸 `320×440`、单调 `requestId` + `3000ms` 超时、基于端口占用的单例保护），均属于不改变产品范围、不锁定外部不可逆契约的内部工程细节；不存在需要标记 `[NEEDS CLARIFICATION]` 的问题。

**Phase 1 后复检**：`data-model.md`、`contracts/mttranslate-control-contract.md` 与 `quickstart.md` 均未越出 `spec.md` 边界，Constitution Check **全部通过**。

## Project Structure

### Documentation (this feature)

```text
specs/025-translate-popup-window/
├── plan.md                                      # 本文件（/speckit-plan 输出）
├── research.md                                  # Phase 0 技术决策记录
├── data-model.md                                # Phase 1 数据模型与状态机
├── quickstart.md                                # Phase 1 构建与联调验证指南
└── contracts/
    └── mttranslate-control-contract.md          # Phase 1 本地回环 HTTP 控制契约
```

### Source Code (repository root)

```text
CMakeLists.txt                                   # 添加 add_subdirectory(tools/translator)
common/i18n/translations/proxima_en_US.ts        # 补充 MTTranslate 英文翻译条目
tools/translator/
├── CMakeLists.txt                               # 定义 MTTranslateCore / MTTranslate / mttranslate_tests
├── core/
│   ├── types.h                                  # WindowMode, AnchorGeometry, LookupDisplayState 等类型
│   ├── window_placement.h / .cpp                # 三种模式纯函数几何计算与屏幕裁剪
│   ├── translator_client.h / .cpp               # 调用 services/translator HTTP 客户端（含防乱序与超时）
│   ├── control_server.h / .cpp                  # 127.0.0.1 HTTP/1.1 + JSON 控制接收端
│   └── lookup_controller.h / .cpp               # 供 QML 绑定的核心控制器与状态编排
├── app/
│   ├── main.cpp                                 # 命令行参数、单例探测、MTI18n 接入与 QML 入口
│   ├── macos/Info.plist.in                      # macOS Bundle 基础描述
│   └── qml/TranslatePopupWindow.qml             # 单窗口竖向布局、标题栏拖动、模式切换与释义展示
└── tests/
    └── mttranslate_tests.cpp                    # 无头 CTest 套件
```

**Structure Decision**: 采用与 `tools/pdf` 同构的 `tools/translator/{core,app,tests}` 目录结构，通过 `MTTranslateCore` 静态库隔离业务逻辑与 QML 界面，确保可在无显示服务器的环境下运行 `mttranslate_tests`。

## Complexity Tracking

> 无宪章违规。拆分 `MTTranslateCore` 与 `MTTranslate` 两个目标为支持无头 CTest 单元测试及与 `tools/pdf` 保持工程一致性的最小必要结构。
