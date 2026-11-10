---
description: "Tasks for 013 Qt bookmark model + star"
---

# Tasks: Qt 书签模型与地址栏收藏

**Prerequisites**: 012 已交付；本目录 design 产物齐全

## Phase 1: Setup

- [X] T001 确认可构建；阅读现有 LocationService / LocationViewModel / FilesPage 侧栏绑定

## Phase 2: Foundational

- [X] T002 实现 `BookmarkService`：建表 `bookmarks`、drop `locations`、CRUD、按 url 查重
- [X] T003 实现 `BookmarkViewModel`：roles、reload、`isStarred`、`toggleBookmark`
- [X] T004 FilesPage 侧栏改绑 BookmarkViewModel；点击 `submitAddress(url)`

## Phase 3: US1–US2 星标

- [X] T005 [US1] 地址栏右侧星标控件 + toggle
- [X] T006 [US1/US2] 星标态随 path / 模型更新；取消收藏刷新列表

## Phase 4: US3 侧栏打开

- [X] T007 [US3] 侧栏点击走 submitAddress（目录/文件/网页由 012/011 分流）

## Phase 5: US4 / Polish

- [X] T008 [US4] 启动 drop locations + 建 bookmarks
- [X] T009 未做搜索/favicon/新窗口（FR-010）；**GUI quickstart 待用户点验**
- [X] T010 `xcodebuild -target MTProxima` 构建通过（macos）；GUI quickstart 待点验

## Order

`T001 → T002–T004 → T005–T006 → T007 → T008–T010`
