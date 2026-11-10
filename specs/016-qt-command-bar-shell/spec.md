# Feature Specification: Qt 情境命令条壳层

**Feature Branch**: `016-qt-command-bar-shell`

**Created**: 2026-11-10

**Status**: Draft

**Input**: User description: "依据 docs/plan/qt-contextual-command-bar.md：在地址栏下方增加情境二级工具栏壳层。有匹配内容模式时自动显示，无匹配则自动隐藏；不可手动开关。本切片只交付壳与 profile 切换占位，不实现具体文件/网页操作按钮行为（留给 017+）。澄清已锁定：自动显隐、删除进废纸篓、P0 单选、新建后选中、重命名冲突报错——后四项在后续切片编码。"

**语言（宪章《语言与文档规范》）**：说明性文字 MUST 使用简体中文。

**依赖**：009–015、012 内容模式（directory/textPreview/imagePreview/fileInfo/web）

**参考（非授权）**：`docs/plan/qt-contextual-command-bar.md`

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 随目录自动出现命令条 (Priority: P1)

作为用户，当活动标签浏览本地目录时，我希望地址栏下方自动出现命令条区域（可先为占位工具组），离开目录模式后该区域按新情境切换或隐藏。

**Independent Test**: 打开目录见命令条；改开网页见网页配置或占位。

**Acceptance Scenarios**:

1. **Given** 活动标签为本地目录，**When** 内容已加载，**Then** 地址栏下方出现命令条（高度>0），且位于地址栏与内容区之间。
2. **Given** 从目录切换到无匹配的空状态或错误导致无有效模式，**Then** 命令条高度为 0、不留空白占位。

---

### User Story 2 - 网页与文件预览切换配置 (Priority: P1)

作为用户，当我在网页、文本预览、图片预览、文件信息之间切换时，命令条展示的配置标识/占位组随之变化，且不可手动关闭命令条。

**Acceptance Scenarios**:

1. **Given** 活动标签为网页，**Then** 命令条显示网页配置（本切片可为占位标签）。
2. **Given** 活动标签为 textPreview / imagePreview / fileInfo，**Then** 分别显示对应配置占位。
3. **Given** 命令条可见，**Then** 界面上不存在关闭/钉住命令条的控件。

---

### User Story 3 - 多标签独立 (Priority: P1)

作为用户，不同标签处于不同模式时，切换标签后命令条与活动标签模式一致。

**Acceptance Scenarios**:

1. **Given** 标签 A 目录、标签 B 网页，**When** 在 A/B 间切换，**Then** 命令条配置分别对应目录/网页。

---

### Edge Cases

- WebEngine 关闭时进入 https 被拒：不显示网页命令条。
- 侧栏显隐不影响命令条布局逻辑。

## Requirements *(mandatory)*

- **FR-001**: 命令条 MUST 位于地址栏行下方。
- **FR-002**: 当活动标签模式属于 {directory, textPreview, imagePreview, fileInfo, web(启用)} 之一时，命令条 MUST 自动显示；否则 MUST 自动隐藏（高度 0）。
- **FR-003**: MUST NOT 提供用户手动显示/关闭命令条的控件。
- **FR-004**: 命令条可见配置 MUST 随活动标签 `contentKind`/`localMode` 切换。
- **FR-005**: 本切片 MUST 为各配置提供可区分的占位 UI（无需实现新建/删除/缩放等真实操作）。
- **FR-006**: 切换标签时命令条 MUST 反映新活动标签模式。
- **FR-007**: 本切片 MUST NOT 交付目录文件操作、网页缩放、文本字号等具体命令行为（017+）。

## Success Criteria *(mandatory)*

- **SC-001**: 目录模式下命令条可见且在地址栏与内容之间。
- **SC-002**: 模式切换后 1 秒内配置切换完成（本机）。
- **SC-003**: 无匹配模式时无残留空白条。
- **SC-004**: 无关闭命令条的入口。

## Assumptions

- 「web」配置仅在网页能力启用且当前为 web 时显示。
- 占位可用短标签文字标识配置名（目录/网页/文本/图片/文件）。
- §7 删除/单选/新建/重命名决策留给 017+ FR。
