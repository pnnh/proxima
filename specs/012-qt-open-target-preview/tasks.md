---
description: "Tasks for 012 Qt open target + local file preview"
---

# Tasks: Qt 打开目标与本地文件预览

**Prerequisites**: 009/010/011 已交付；本目录 plan/spec/research/data-model/contracts/quickstart

**语言（宪章）**：本文件说明性文字使用简体中文。

## Phase 1: Setup

- [X] T001 确认当前工程可构建（沿用既有 CMake preset）；浏览 FilesPage 中 FolderDialog与「+」及地址栏布局，对照 quickstart.md —— macos preset **BUILD SUCCEEDED**

## Phase 2: Foundational（阻塞所有用户故事）

- [X] T002 扩展 `navigation_session.h/.cpp`：`localMode` + 预览属性；历史恢复 file 项时重探测类型
- [X] T003 扩展本地 `submitAddress`：可访问文件；directory/textPreview/imagePreview/fileInfo 分类与白名单
- [X] T004 强化规范化（`file://`、`~/`、Windows 盘符）；修复 `quark::ResolvePath` 剥离后返回值；新增 `quark/tests/string/resolve_path_test.cpp`（macos 预设无 QuarkTest 目标，代码已挂入 tests CMake）
- [X] T005 移除工具栏「+ → locations」；对话框仅服务打开目标

## Phase 3: US1 打开目录 (P1)

- [X] T006 [US1] 地址栏最左侧打开控件 + 菜单（打开文件夹 / 打开文件）→ `submitAddress`
- [X] T007 [US1] 取消选择器不改状态；目录路径逻辑已接统一导航 —— **需 GUI 点验** quickstart A

## Phase 4: US2 文本只读 (P1)

- [X] T008 [US2] `TextPreviewPane.qml`：只读；512KiB 截断提示
- [X] T009 [US2] `localMode=textPreview` 时 Loader 切换；与 web 互斥

## Phase 5: US3 图片预览 (P1)

- [X] T010 [US3] `ImagePreviewPane.qml`：居中 `PreserveAspectFit`；失败报错
- [X] T011 [US3] 白名单扩展名走 imagePreview

## Phase 6: US4 文件元数据 (P1)

- [X] T012 [US4] `FileInfoPane.qml`：名称/大小/修改时间
- [X] T013 [US4] 默认兜底 fileInfo

## Phase 7: US5 单选与旧入口 (P1)

- [X] T014 [US5] FileDialog/FolderDialog 均为单选；菜单每次只开一种
- [X] T015 [US5] 旧「+」入口已移除

## Phase 8: US6 手输路径 (P2)

- [X] T016 [US6] 手输与打开图标同走 `submitAddress` —— **需 GUI 点验**
- [X] T017 [US6] `file://` + Windows 盘符规范化已实现；Windows 实机待验；ResolvePath 单测已添加

## Phase 9: 历史 / 列表双击 / Polish

- [X] T018 后退/前进/刷新走 `presentHistoryEntry` / `updateLocalPresentation`；多标签 per-session
- [X] T019 列表双击改为 `submitAddress`
- [X] T020 未实现收藏/星标/侧栏重定义（FR-014）；quickstart 余项 **需 GUI**
- [X] T021 构建通过；纯目录/网页代码路径未改契约语义 —— **建议 GUI 冒烟**

## Dependencies

```text
T001 → T002–T005 → T006–T007 → T008–T013 → T014–T015 → T016–T017 → T018–T021
```

## Implementation Strategy

1. MVP：打开目录 + 移除旧「+」 ✅  
2. 文本 / 图片 / fileInfo ✅  
3. 手输 / 历史 / 双击 ✅  
4. 收藏夹仍属 013+
