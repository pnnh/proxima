# Implementation Plan: Qt 文件壳本地导航（地址栏与历史）

**Branch**: `009-qt-shell-navigation`（当前 git 分支为 `main`；`before_plan` 未注册建分支钩子，规格目录名与 git 分支名独立）

**Date**: 2026-11-09

**Spec**: [spec.md](./spec.md)

**Status**: Constitution Check PASSED；Phase 0/1 已执行

## Summary

为 Linux 第一方 Qt 文件壳补齐资源管理器式本地导航 chrome：可编辑地址栏（本地绝对路径 / `file://` / `~/`）、后退/前进/刷新，以及单会话双向导航历史。改造集中在 [`linux/proxima/`](../../linux/proxima/) 文件页壳与内容区；复用现有 `FileViewModel` + 侧栏「位置」与 quark 本地列目录，不引入多标签、WebEngine 或远程 FS。

技术方案：将目前散落在 [`FilesDetail.qml`](../../linux/proxima/content/pages/files/FilesDetail.qml) 的仅后退历史提升为统一的导航会话状态（含前进栈与当前路径）；在 [`FilesPage.qml`](../../linux/proxima/content/pages/files/FilesPage.qml) 顶栏接入地址栏与后退/前进/刷新；路径解析复用 `quark::ResolvePath` 与既有 `QUrl::toLocalFile` 模式，并在切换前校验目标为可访问目录。

## Technical Context

以下为客观事实，均可在现有仓库核实（宪章原则 II：已存在取值可沿用并写明来源）：

**Language/Version**: C++23 + QML — 来源：根 [README.md](../../README.md) Linux 栈说明；[`linux/proxima/CMakeLists.txt`](../../linux/proxima/CMakeLists.txt)

**Primary Dependencies**: Qt 6（Core / Qml / Quick / Gui / QuickControls2 / Widgets / QuickDialogs2 / ShaderTools）、`quark::quark`、Boost（含 filesystem/url 等已链接组件）— 来源：[`linux/proxima/CMakeLists.txt`](../../linux/proxima/CMakeLists.txt)；预设 Qt 路径见根 `CMakePresets.json`（Qt 6.11.1）

**Storage**: 侧栏「位置」继续使用既有 SQLite（`LocationService` / `Library.db`）；本特性导航历史为**会话内瞬态**，不新增持久化表 — 来源：既有 location 服务；spec 未要求历史持久化

**Testing**: [`linux/proxima/tests/`](../../linux/proxima/tests/) 已有文件列举等用例（如 `tests/files/file.cpp`）；GUI 验收以 [quickstart.md](./quickstart.md) 手工场景为主

**Target Platform**: Ubuntu 24.04 LTS x86_64 为第一方验收平台 — 来源：[`linux/proxima/README.md`](../../linux/proxima/README.md)

**Project Type**: 桌面 Qt Quick 应用（文件壳为改造主战场）

**Performance Goals**: 遵循 spec SC-001（地址栏跳转 3 秒内完成）；无其它量化性能目标

**Constraints**:

- 授权范围仅限单标签本地导航（spec FR-015）；禁止交付多标签 / `http(s)` / 远程 FS
- 不引入 Kepler 008 虚拟路径语义（spec Assumptions）
- 最小改动：优先接线既有 `FilesPage` / `FilesDetail` / `FileViewModel` / `AppNav`，避免重做列表 UX

**Scale/Scope**: 单机桌面文件壳；主要触点为顶栏 chrome + 内容区历史 + 路径解析校验；不改笔记/图片等旁路页

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

*对照 `.specify/memory/constitution.md` v2.0.0 原则 I–VI；对用户未显式指定事项执行判定程序 (a)–(e)。*

### 原则 I–VI 合规性

| 原则 | 核对结果 |
| --- | --- |
| I. 显式需求是唯一授权范围 | ✅ 仅围绕 spec FR-001–FR-016 与 US1–US4；多标签/网页/远程 FS 明确 Out of Scope |
| II. 未决策不得默认 | ✅ 产品边界已由用户在伞形计划确认（1A/2A）并写入 009 spec；本阶段无新增影响 (a)–(e) 的未决项 |
| III. 推荐不是批准 | ✅ 未将 docs/plan 技术草图当作额外产品需求；仅作背景参考 |
| IV. 内部细节低摩擦 | ✅ 历史状态落点（C++/QML）、错误提示控件形态、路径规范化调用顺序等记为内部细节（见 Phase 0） |
| V. 最小必要修改与实施边界 | ✅ 改造锚定文件壳既有文件；不扩展旁路页面与 WebEngine |
| VI. 预授权质量基线 | N/A（本阶段无实现代码） |

### 判定程序 (a)–(e) 结果

**无 BLOCKING `[NEEDS CLARIFICATION]`。** 下列事项全部为否于 (a)–(e)，按原则 IV 单行记录：

1. **导航历史状态存放位置**（提升为可复用的导航会话对象，或仍以 QML 状态承载但补齐前进）— 仅实现结构，不改变 FR 定义的外部行为。
2. **失败提示 UI 形态**（内容区横幅 / 简短提示条等）— spec 已要求「可理解提示」，具体控件属展示实现。
3. **`file://` 与 `~/` 解析调用顺序**（`QUrl::toLocalFile` + `quark::ResolvePath` 组合）— 内部算法；对外仍满足 FR-006/FR-007。
4. **刷新实现方式**（再次调用既有 `loadData` / 等价重载）— 内部。

### 门禁结论

**PASSED** — 可进入 Phase 0/1。

### Post-Design Re-check（Phase 1 完成后）

[data-model.md](./data-model.md)、[contracts/local-path-navigation-contract.md](./contracts/local-path-navigation-contract.md)、[quickstart.md](./quickstart.md) 未新增持久化 schema、未新增外部依赖、未授权 WebEngine/多标签。判定程序复核与上表一致，**PASSED**。

## Project Structure

### Documentation (this feature)

```text
specs/009-qt-shell-navigation/
├── plan.md              # 本文件
├── research.md          # Phase 0
├── data-model.md        # Phase 1
├── quickstart.md        # Phase 1
├── contracts/           # Phase 1
│   └── local-path-navigation-contract.md
└── tasks.md             # 由 /speckit-tasks 生成（本命令不创建）
```

### Source Code（本特性预期触点）

```text
linux/proxima/
├── content/
│   ├── components/AppNav.qml          # 前进等控件接线（现有多为装饰）
│   ├── pages/files/
│   │   ├── FilesPage.qml              # 顶栏：地址栏 + 导航按钮
│   │   └── FilesDetail.qml            # 列表进入子目录；与历史会话联动
│   └── sources/
│       ├── file.{h,cpp}               # FileViewModel；必要时暴露刷新/加载结果
│       └──（可选）navigation 会话类型   # 若 C++ 承载历史；否则状态留在 QML
├── CMakeLists.txt                     # 仅当新增 QML_ELEMENT 源文件时登记
└── tests/                             # 可选：路径解析/历史单元测试
```

**Structure Decision**: 沿用单一 Qt 应用树 `linux/proxima/`；不新建独立工程。导航状态优先落在文件壳内，不改 `App.qml` 多工具路由 IA。

## Complexity Tracking

> 无宪章违规需合理化。本表留空。
