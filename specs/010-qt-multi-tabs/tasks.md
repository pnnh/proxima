---
description: "Task list for Qt 文件壳多标签会话"
---

# Tasks: Qt 文件壳多标签会话

**Input**: `/specs/010-qt-multi-tabs/`

**Prerequisites**: plan.md、spec.md、research.md、data-model.md、contracts/tab-session-contract.md、quickstart.md；依赖 009 已交付

**Tests**: 无强制自动化测试；验收以 quickstart 手工为准

**语言**: 任务描述简体中文；路径/符号可英文

## Phase 1: Setup

- [X] T001 确认 009 基线可构建（`cmake --preset linux` && `cmake --build --preset linux`）

## Phase 2: Foundational

- [X] T002 在 `linux/proxima/content/pages/files/FilesPage.qml` 引入标签列表状态（至少含 id、title、session 引用）与 `activeIndex`，启动时创建第一个标签并绑定其 `NavigationSession`
- [X] T003 将地址栏、后退/前进/刷新、错误条从固定 `navSession` 改为绑定**活动标签**会话（`activeSession`）
- [X] T004 将 `FilesDetail.navigationSession` 与侧栏 `pathChanged`→`resetTo` 改为仅作用于活动会话

**Checkpoint**: 单标签行为与 009 等价

## Phase 3: User Story 1 - 标签栏与切换 (P1) 🎯 MVP

- [X] T005 [US1] 在 `FilesPage.qml` 增加可见标签栏，列出标签并高亮活动项
- [X] T006 [US1] 实现点击标签切换 `activeIndex`：换绑内容区与 chrome；切换时退出地址栏编辑
- [X] T007 [US1] 按 quickstart 场景 1 手动验证—— 实现已就绪；**GUI 待用户**

## Phase 4: User Story 2 - 新建标签 (P1)

- [X] T008 [US2] 实现「+」新建：创建独立 `NavigationSession`、追加标签、设为活动
- [X] T009 [US2] 确认新标签导航不影响旧标签会话（切回验证）
- [X] T010 [US2] 按 quickstart 场景 2 手动验证—— 实现已就绪；**GUI 待用户**

## Phase 5: User Story 3 - 关闭标签 (P1)

- [X] T011 [US3] 实现标签关闭：`tabs.length==1` 时禁用/忽略；否则移除并按「先右后左」选活动标签
- [X] T012 [US3] 关闭活动标签后 chrome/内容区同步新活动会话
- [X] T013 [US3] 按 quickstart 场景 3 手动验证—— 实现已就绪；**GUI 待用户**

## Phase 6: User Story 4 - 标题 (P2)

- [X] T014 [US4] 由活动/各标签 `currentPath` 末段派生并更新 `title`
- [X] T015 [US4] 按 quickstart 场景 4 手动验证—— 实现已就绪；**GUI 待用户**

## Phase 7: Polish

- [X] T016 按 quickstart 场景 5 确认单标签 009 回归—— 实现保持单标签路径；**GUI 待用户**
- [X] T017 确认未引入 WebEngine/多窗口/远程 FS；范围符合 FR-012—— 已核对，仅 FilesPage 多标签

## Dependencies

`T001 → T002–T004 → T005–T007 → T008–T010 → T011–T013 → T014–T015 → T016–T017`

## MVP

完成 Phase 1–3（可切换的多标签展示）即可演示；建议一并完成 US2/US3 再交付。
