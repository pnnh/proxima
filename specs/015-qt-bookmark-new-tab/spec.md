# Feature Specification: Qt 收藏夹新标签打开

**Feature Branch**: `015-qt-bookmark-new-tab`

**Created**: 2026-11-10

**Status**: Draft

**Input**: User description: "依据 docs/plan/qt-unified-url-bookmarks.md 第四切片：侧栏收藏支持在新标签打开；提供可发现入口（如右键菜单）。不做新窗口。单击仍为当前标签打开（013）。docs/plan 仅作构思参考。"

**语言（宪章《语言与文档规范》）**：说明性文字 MUST 使用简体中文。

**依赖**：[`013`](../013-qt-bookmark-model/)、[`014`](../014-qt-bookmark-sidebar/)、[`010`](../010-qt-multi-tabs/)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 新标签打开收藏 (Priority: P1)

作为用户，我希望将侧栏某条收藏在**新标签**中打开，且新标签成为活动标签并导航到该 URL。

**Why this priority**: 伞形本期能力（相对新窗口）。

**Independent Test**: 右键（或等价菜单）选「新标签打开」→ 新标签出现且内容正确。

**Acceptance Scenarios**:

1. **Given** 侧栏有一书签，**When** 用户选择「在新标签打开」，**Then** 新增一个标签，活动标签为该新标签，内容与地址对应书签 URL。
2. **Given** 原活动标签有未保存的浏览状态，**When** 新标签打开书签，**Then** 原标签状态保持不变。

---

### User Story 2 - 当前标签打开仍可用 (Priority: P1)

作为用户，我希望单击仍在当前标签打开；菜单中可明确「打开」与「新标签打开」。

**Acceptance Scenarios**:

1. **Given** 侧栏书签，**When** 单击行，**Then** 仍在当前活动标签打开（013 行为）。
2. **Given** 用户打开上下文菜单，**Then** 至少可见「打开」与「在新标签打开」（文案可微调）。

---

### Edge Cases

- 仅一个标签时新标签打开后标签数变为 2，可关闭新标签。
- 网页能力关闭时对新标签打开 https：新标签创建后按 011 提示拒绝，不崩溃。

## Requirements *(mandatory)*

- **FR-001**: 用户 MUST 能将侧栏书签在新标签中打开。
- **FR-002**: 新标签 MUST 成为活动标签并导航至该书签 URL（统一 submit 管道）。
- **FR-003**: 单击当前标签打开 MUST 保持不变。
- **FR-004**: MUST 提供可发现的「新标签打开」入口（右键菜单可接受）。
- **FR-005**: MUST NOT 提供新窗口打开。

## Success Criteria *(mandatory)*

- **SC-001**: 「新标签打开」后标签数 +1，新标签地址/内容与书签一致。
- **SC-002**: 原标签内容不被覆盖。
- **SC-003**: 界面无「新窗口」入口。

## Assumptions

- 复用 010 `createTab`；创建后对 new session `submitAddress`。
- 菜单同时提供「打开」（当前标签）与「在新标签打开」；「取消收藏」可保留在菜单或沿用 014 行内 ×。
