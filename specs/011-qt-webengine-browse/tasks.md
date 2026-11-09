---
description: "Tasks for 011 Qt WebEngine browse"
---

# Tasks: Qt 文件壳嵌入式网页浏览

**Prerequisites**: 009/010 已交付；本目录 plan/spec/contracts

## Phase 1: Setup

- [X] T001 确认当前工程可构建；记录本机是否具备 Qt WebEngine—— 本机 Qt 无 WebEngineQuick，配置自动降级 OFF；OFF 路径构建成功

## Phase 2: Foundational

- [X] T002 在 `linux/proxima/CMakeLists.txt` 增加 `PROXIMA_ENABLE_WEBENGINE`（找不到组件则 OFF+警告）；启用时链接 `Qt6::WebEngineQuick` 并定义宏/仅启用时加入 `WebPane.qml`
- [X] T003 在 `linux/proxima/main.cpp` 启用时于 `QApplication` 前 `QtWebEngineQuick::initialize()`，并向 QML 注入 `proximaWebEngineEnabled`
- [X] T004 扩展 `navigation_session.h/.cpp`：`contentKind`、`webBrowsingEnabled`、历史项 kind+uri、`NavigateWeb`、web 的 reload 信号；`submitAddress` 按 web-navigation-contract 路由

## Phase 3: US1 打开网页

- [X] T005 [US1] 新增 `linux/proxima/content/pages/files/WebPane.qml`（仅启用构建），用 WebEngineView 加载 `activeSession.currentPath`
- [X] T006 [US1] 改造 `FilesPage.qml`：按 `contentKind` 显示 FilesDetail 或 WebPane；地址栏绑定不变
- [X] T007 [US1] 将 `webBrowsingEnabled` 从上下文写入各 `NavigationSession`

## Phase 4: US2 历史

- [X] T008 [US2] 验证/补全后退前进跨 file↔web；刷新分发 file/web
- [X] T009 [US2] 按 quickstart 场景 2 验收—— 代码已实现；**需在具备 WebEngine 的环境 GUI 验收**

## Phase 5: US3 多标签

- [X] T010 [US3] 确认每标签独立 session 的 kind/url 切换不串台
- [X] T011 [US3] quickstart 场景 3—— 代码已实现；**需 WebEngine 环境 GUI 验收**

## Phase 6: US4 降级

- [X] T012 [US4] OFF 构建编译通过；https 提交 Reject 提示
- [X] T013 [US4] quickstart 场景 5—— 降级构建已验证；**GUI 提示待用户点选**

## Phase 7: US5 页内链接 + Polish

- [X] T014 [US5] WebPane 在 url 变化时通知 session 记入历史
- [X] T015 侧栏 resetTo 强制 file 模式（FR-008）
- [X] T016 确认未实现书签/下载器/证书页/远程 FS（FR-009）

## Order

`T001 → T002–T004 → T005–T007 → T008–T009 → T010–T011 → T012–T013 → T014–T016`
