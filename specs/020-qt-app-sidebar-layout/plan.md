# Implementation Plan: Qt 应用级主侧边栏全高布局

**Branch**: `020-qt-app-sidebar-layout` | **Date**: 2026-11-10 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/020-qt-app-sidebar-layout/spec.md`

## Summary

将 `FilesPage` 收藏侧栏改为应用级 chrome：全高贴窗口左右顶底；展开钮固定在窗口左上；展开时标签栏/地址栏/命令条/内容整体右移。收藏行为（013–015）不变；不实现情境侧边栏。

## Technical Context

**Language/Version**: QML（Qt 6）+ 既有 C++ Bookmark 模型  
**Primary Dependencies**: Qt Quick Controls；无新依赖  
**Storage**: N/A（沿用 Bookmark 持久化）  
**Testing**: 手工按 quickstart 验收；macos preset 构建  
**Target Platform**: Qt 桌面（macOS 为主验证）  
**Project Type**: desktop-app（`linux/proxima` Files 壳）  
**Performance Goals**: 布局切换即时，无强制动画  
**Constraints**: 仅改 `FilesPage.qml` 布局锚点；宽度沿用 `sidebarWidth`  
**Scale/Scope**: 单页 chrome 重构

## Constitution Check

*Language：本 plan 及同特性产物说明性文字使用简体中文。*

| 原则 | 判定 |
|------|------|
| I 授权范围 | ✅ 仅布局与显隐几何；收藏语义不改；情境侧栏不实现 |
| II Assumption | ✅ 宽度沿用 `FilesPage.sidebarWidth`（既有代码）；收起态标签行避让展开钮 |
| III 推荐≠批准 | ✅ 无额外产品语义 |
| IV 内部细节 | ✅ 锚点/z-order/侧栏顶留白为内部实现 |
| V 最小修改 | ✅ 触碰 `FilesPage.qml`（必要时微调侧栏内边距） |
| VI 质量基线 | ✅ 不发明新收藏规则 |

**判定程序**：无未决外部行为需 `[NEEDS CLARIFICATION]`。

**阶段报告**：
1. **新增 Assumption**：侧栏顶预留 `tabBarHeight` 以免与固定展开钮重叠——依据 FR-003/004 与现有 `tabBarHeight`。  
2. **默认值**：无动画；`z` 提高展开钮。  
3. **超出显式需求**：无。  
4. **触碰文件**：`FilesPage.qml`（必需）。  
5. **用户委派**：用户「继续」批准 plan→tasks→implement 已写入范围。

## Project Structure

### Documentation (this feature)

```text
specs/020-qt-app-sidebar-layout/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
└── tasks.md
```

### Source Code

```text
linux/proxima/content/pages/files/FilesPage.qml
```

**Structure Decision**: 仅调整 FilesPage 内锚点与控件层级；不新增 QML 文件。

## Complexity Tracking

无宪章违规需辩护。
