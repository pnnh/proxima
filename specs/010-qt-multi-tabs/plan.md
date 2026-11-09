# Implementation Plan: Qt 文件壳多标签会话

**Branch**: `010-qt-multi-tabs`（当前 git 分支为 `main`；规格目录名与分支名独立）

**Date**: 2026-11-09

**Spec**: [spec.md](./spec.md)

**Status**: Constitution Check PASSED；Phase 0/1 已执行

## Summary

在 009 已交付的 `NavigationSession` + 地址栏/后退前进刷新之上，为 Qt 文件壳增加多标签：每标签独立导航会话；标签栏支持新建、切换、关闭（至少保留一标签）；chrome 始终绑定活动标签。不引入 WebEngine 与远程 FS。

技术方案：在 [`FilesPage.qml`](../../linux/proxima/content/pages/files/FilesPage.qml) 增加标签条与标签模型；每标签持有（或惰性创建）一个 `NavigationSession`；内容区 `FilesDetail` 绑定活动会话；复用 009 地址栏逻辑，将 `navSession` 改为「当前活动会话」引用。

## Technical Context

**Language/Version**: C++23 + QML — 来源：009 plan / 根 README

**Primary Dependencies**: Qt 6 Quick/Controls（既有）；`NavigationSession`（009）— 来源：[`navigation_session.h`](../../linux/proxima/content/sources/navigation_session.h)

**Storage**: 标签与历史均为会话内瞬态；不持久化 — spec 未要求恢复会话

**Testing**: GUI 以 [quickstart.md](./quickstart.md) 手工验收；可选纯逻辑单测非强制

**Target Platform**: Ubuntu 24.04 第一方；本机亦可 macOS + linux preset 构建验证 — 与 009 一致

**Project Type**: 桌面 Qt Quick 文件壳

**Performance Goals**: SC-001 切换 1 秒内一致

**Constraints**: FR-012 禁止网页标签与远程 FS；关闭最后标签禁止导致零标签；最小改动锚定 FilesPage

**Scale/Scope**: 单窗口文件壳内标签条 + 活动会话切换

## Constitution Check

| 原则 | 结果 |
| --- | --- |
| I | ✅ 仅 FR-001–FR-013；网页/远程 Out of Scope |
| II | ✅ 关闭规则/新标签初始路径已在 Assumptions，无新增 BLOCKING 未决 |
| III | ✅ 未把 docs/plan 技术草图当额外需求 |
| IV | ✅ 标签模型用 QML ListModel vs C++ 为内部细节 |
| V | ✅ 不改 Kepler/WinUI；不引入 WebEngine |
| VI | N/A |

**判定程序**：标签条布局控件选型、是否用 `StackLayout`/`Loader` 缓存每标签内容区 — (a)–(e) 全否，内部细节（见 research）。

**门禁**：**PASSED**

### Post-Design Re-check

Phase 1 产物未新增持久化 schema / 外部依赖 / WebEngine。**PASSED**

## Project Structure

### Documentation

```text
specs/010-qt-multi-tabs/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/tab-session-contract.md
└── tasks.md   # /speckit-tasks
```

### Source（预期触点）

```text
linux/proxima/content/pages/files/FilesPage.qml   # 标签栏 + 活动会话绑定
linux/proxima/content/pages/files/FilesDetail.qml # 继续绑定注入的 session
linux/proxima/content/sources/navigation_session.* # 复用；仅当需 title 辅助时微调
# 可选：tab_model 或纯 QML ListModel
```

**Structure Decision**: 不新建工程；标签状态优先落在 FilesPage（及必要的轻量模型）。

## Complexity Tracking

无违规项。
