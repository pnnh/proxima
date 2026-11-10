---
description: "Tasks for 020-qt-app-sidebar-layout"
---

# Tasks: Qt 应用级主侧边栏全高布局

**Input**: plan.md / spec.md / research.md  
**Tests**: 手工按 quickstart（无强制自动化测试任务）

## Phase 1: Foundational

- [X] T001 [P] 将展开/收起控件提升为 `FilesPage` 根级，固定左上，提高 z；从 `tabBar` 内移除原嵌入实现
- [X] T002 主侧栏 `leftNavView` 改为全高（顶/底贴 `FilesPage`），顶区预留 `tabBarHeight` 给展开钮；宽仍由 `sidebarVisible`×`sidebarWidth` 控制

## Phase 2: User Story 3 — 主 chrome 推挤

- [X] T003 [US3] `tabBar` / `topToolbar` / `commandBar` / `errorBar` / `myLoader` 左缘统一贴 `leftNavView.right`；收起时标签行左侧避让固定展开钮

## Phase 3: User Story 4 — 收藏回归

- [X] T004 [US4] 确认 BookmarkViewModel/搜索/列表/菜单仍可用；加收藏自动展开等既有行为不破坏

## Phase 4: 验证

- [X] T005 按 quickstart 手工点验 + 构建通过

## Dependencies

T001 → T002 → T003 → T004 → T005

## Implementation Strategy

先固定按钮与全高侧栏，再统一主 chrome 左缘，最后回归收藏与构建。
