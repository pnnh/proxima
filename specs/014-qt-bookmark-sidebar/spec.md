# Feature Specification: Qt 侧栏收藏夹增强

**Feature Branch**: `014-qt-bookmark-sidebar`

**Created**: 2026-11-10

**Status**: Draft

**Input**: User description: "依据 docs/plan/qt-unified-url-bookmarks.md 第三切片：增强侧栏收藏夹——类型图标三态（目录/文件/网页，网页优先 favicon 否则通用图标）；完整 URL 过长裁剪 + tooltip；支持取消收藏与搜索过滤。打开（当前标签）已由 013 交付。新标签打开留给 015。docs/plan 仅作构思参考。"

**语言（宪章《语言与文档规范》）**：用户故事、验收场景、功能需求、成功标准等说明性文字 MUST 使用简体中文；类名、路径、协议等技术标识可保留英文。

**依赖**：[`specs/013-qt-bookmark-model`](../013-qt-bookmark-model/)

**参考（非授权）**：[`docs/plan/qt-unified-url-bookmarks.md`](../../docs/plan/qt-unified-url-bookmarks.md) §3.4–§3.5、§7.2。

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 类型图标与 URL 展示 (Priority: P1)

作为用户，我希望侧栏每条收藏左侧有类型图标（目录/文件/网页），主文案为完整 URL；过长时裁剪，悬停显示完整 URL。

**Why this priority**: 伞形锁定的展示规则。

**Independent Test**: 分别收藏目录、文件、网页后查看侧栏图标与 tooltip。

**Acceptance Scenarios**:

1. **Given** 侧栏有 directory / file / web 三类书签，**Then** 三类图标可区分。
2. **Given** 网页书签且能取得 favicon，**Then** 使用 favicon；否则使用通用网页图标。
3. **Given** URL 长于侧栏宽度，**Then** 文案裁剪显示，悬停 tooltip 为完整 URL。

---

### User Story 2 - 侧栏取消收藏 (Priority: P1)

作为用户，我希望在侧栏可取消某条收藏，取消后该项消失且若当前地址即该项则星标恢复未收藏。

**Why this priority**: 013 仅地址栏星标可取消；侧栏内取消是收藏夹基本能力。

**Independent Test**: 侧栏对某项执行取消 → 列表无该项；星标态正确。

**Acceptance Scenarios**:

1. **Given** 侧栏有一书签，**When** 用户取消收藏该条，**Then** 该项从列表移除并持久化删除。
2. **Given** 取消的正是当前活动地址，**Then** 地址栏星标变为未收藏。

---

### User Story 3 - 搜索过滤 (Priority: P1)

作为用户，我希望在侧栏输入关键词，仅显示 URL 包含该关键词的书签（不区分大小写即可）。

**Why this priority**: 伞形本期能力含搜索。

**Independent Test**: 多条书签时输入部分 URL 片段，列表缩小；清空恢复。

**Acceptance Scenarios**:

1. **Given** 侧栏有多条书签，**When** 用户在搜索框输入某 URL 子串，**Then** 仅匹配项可见。
2. **Given** 搜索框被清空，**Then** 全部书签重新可见。

---

### Edge Cases

- 无书签时列表为空，搜索框仍可用。
- favicon 加载失败：回退通用网页图标，不崩溃。
- 搜索无匹配：显示空列表而非错误。

## Requirements *(mandatory)*

- **FR-001**: 侧栏书签行 MUST 显示类型图标：`directory` / `file` / `web` 三态可区分。
- **FR-002**: `web` 类型 MUST 在可取得 favicon 时显示 favicon，否则 MUST 显示通用网页图标。
- **FR-003**: 主文案 MUST 为完整规范 URL；过长 MUST 裁剪；悬停 MUST 以 tooltip 展示完整 URL。
- **FR-004**: 用户 MUST 能从侧栏取消收藏某条书签。
- **FR-005**: 侧栏 MUST 提供搜索输入；过滤依据为 URL 子串匹配（大小写不敏感可接受）。
- **FR-006**: 单击行打开（当前活动标签）行为 MUST 保持 013。
- **FR-007**: 本特性 MUST NOT 交付新窗口打开、新标签打开（015）、重命名、排序分组、书签同步。

## Key Entities

- 沿用 013 **Bookmark**；展示层增加图标解析与过滤查询。

## Success Criteria *(mandatory)*

- **SC-001**: 三类书签图标在侧栏可肉眼区分。
- **SC-002**: 长 URL 悬停可见完整 tooltip。
- **SC-003**: 侧栏取消收藏后列表与星标态一致，重启后仍不出现该项。
- **SC-004**: 搜索可将可见项缩小到匹配子集；清空后恢复全部。

## Assumptions

- favicon：可用基于主机名的公开图标服务或页内图标 URL；失败则通用图标。不强制本地缓存库。
- 取消收藏 UI：行内按钮或明确菜单项均可，须可发现。
- 新标签打开明确属 015。
