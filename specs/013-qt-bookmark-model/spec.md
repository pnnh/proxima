# Feature Specification: Qt 书签模型与地址栏收藏

**Feature Branch**: `013-qt-bookmark-model`

**Created**: 2026-11-10

**Status**: Draft

**Input**: User description: "依据 docs/plan/qt-unified-url-bookmarks.md 第二切片：以书签模型替换旧 locations；地址栏最右侧收藏/取消收藏当前规范地址；收藏出现在左侧栏并可点击在当前活动标签打开。旧 locations 推荐清空重建。侧栏精细展示（favicon、搜索过滤、新标签打开）留给 014/015。docs/plan 仅作构思参考。"

**语言（宪章《语言与文档规范》）**：用户故事、验收场景、功能需求、成功标准等说明性文字 MUST 使用简体中文；类名、路径、协议等技术标识可保留英文。

**依赖（已交付基线）**：

- [`specs/009-qt-shell-navigation`](../009-qt-shell-navigation/) — 地址栏
- [`specs/010-qt-multi-tabs`](../010-qt-multi-tabs/) — 多标签
- [`specs/011-qt-webengine-browse`](../011-qt-webengine-browse/) — http(s)
- [`specs/012-qt-open-target-preview`](../012-qt-open-target-preview/) — 本地目录/文件预览与统一提交

**参考（非授权）**：[`docs/plan/qt-unified-url-bookmarks.md`](../../docs/plan/qt-unified-url-bookmarks.md) 切片「013-qt-bookmark-model」及澄清 §7.2–§7.4。

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 收藏当前地址 (Priority: P1)

作为用户，我希望点击地址栏最右侧的收藏控件，把当前活动标签的规范地址加入收藏夹，并在左侧栏看到该项。

**Why this priority**: 收藏的最小可感知闭环。

**Independent Test**: 打开某目录或网页 → 点星标 → 侧栏出现对应项。

**Acceptance Scenarios**:

1. **Given** 活动标签当前为本地目录且地址栏有有效路径，**When** 用户点击收藏，**Then** 该地址被持久化收藏，左侧栏出现对应条目，收藏控件变为「已收藏」态。
2. **Given** 活动标签当前为本地文件预览，**When** 用户点击收藏，**Then** 文件地址被收藏并出现在侧栏。
3. **Given** 网页浏览已启用且活动标签为 `http`/`https` 页，**When** 用户点击收藏，**Then** 该 URL 被收藏并出现在侧栏。

---

### User Story 2 - 取消收藏 (Priority: P1)

作为用户，我希望对已收藏的当前地址再次点击收藏控件即可取消收藏，侧栏对应项消失。

**Why this priority**: 与收藏对称的最小能力。

**Independent Test**: 已收藏地址上再点星标 → 侧栏项移除且控件恢复未收藏态。

**Acceptance Scenarios**:

1. **Given** 当前地址已收藏，**When** 用户再次点击收藏控件，**Then** 该地址不再处于收藏状态，左侧栏不再显示该项（或立即移除）。
2. **Given** 用户切换到另一已收藏地址，**Then** 收藏控件显示为已收藏态。

---

### User Story 3 - 从侧栏打开收藏 (Priority: P1)

作为用户，我希望点击左侧栏中的某条收藏，在**当前活动标签**打开该地址（走与地址栏提交相同的导航分流）。

**Why this priority**: 证明侧栏已是收藏夹入口而非旧「位置添加」列表。

**Independent Test**: 收藏一目录与一文件后分别点击侧栏项，内容区与地址栏正确。

**Acceptance Scenarios**:

1. **Given** 侧栏有一条本地目录收藏，**When** 用户点击该条目，**Then** 活动标签打开该目录列表，地址栏为对应地址。
2. **Given** 侧栏有一条本地文件收藏，**When** 用户点击，**Then** 活动标签进入该文件的预览/元数据模式（延续 012）。
3. **Given** 侧栏有一条网页收藏且网页能力启用，**When** 用户点击，**Then** 活动标签加载该 URL。

---

### User Story 4 - 旧 locations 数据策略 (Priority: P1)

作为用户/开发者，我希望升级后不再依赖旧 `locations` 语义；早期位置数据被清空或迁为 file 类书签，且应用可正常启动。

**Why this priority**: 伞形 §7.4 已锁定二选一；本切片必须落地其一。

**Independent Test**: 启动后侧栏仅反映书签模型；旧「+ 添加位置」行为已不存在（012 已移除）。

**Acceptance Scenarios**:

1. **Given** 本特性交付后首次启动，**When** 查看侧栏，**Then** 不再以旧 locations 专用写入路径新增条目；书签增删仅通过收藏控件（及本切片允许的取消方式）进行。
2. **Given** 实现选择「清空重建」，**Then** 旧 locations 行不自动出现在新收藏夹中，且应用无因缺表/迁移失败而崩溃。

---

### Edge Cases

- 当前地址为空或无效：收藏控件不可用或点击无效果并可选提示。
- 重复收藏同一规范 URL：保持单条，不产生重复行。
- 网页能力关闭时收藏 http(s)：允许已存书签仍显示；打开时按 011 拒绝并提示。
- 侧栏隐藏时：收藏仍成功写入；再次显示侧栏可见新项。
- 规范 URL 一致性：手输路径与 `file://` 等价地址应视为同一收藏键（实现须有明确规范化规则）。

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 系统 MUST 持久化书签，每条至少包含：唯一标识、规范 URL、类型（目录 / 文件 / 网页）。
- **FR-002**: 地址栏最右侧 MUST 提供收藏控件；未收藏与已收藏 MUST 有可区分视觉状态。
- **FR-003**: 点击收藏控件 MUST 切换当前活动标签规范地址的收藏状态（未收藏→收藏，已收藏→取消）。
- **FR-004**: 可收藏对象 MUST 包括：本地目录、本地文件、`http`/`https` URL（在地址有效的前提下）。
- **FR-005**: 左侧栏 MUST 展示书签列表（取代旧 locations 作为侧栏数据源语义）。
- **FR-006**: 点击侧栏书签 MUST 在当前活动标签导航至该 URL（复用统一 `submitAddress` 或等价管道）。
- **FR-007**: 同一规范 URL MUST NOT 重复出现多条书签。
- **FR-008**: 旧 `locations` 数据 MUST 按「清空重建」处理（伞形推荐路径）；MUST 在 plan 中写明；MUST NOT 再提供「+ 写入 locations」入口。
- **FR-009**: 当前地址变化时，收藏控件状态 MUST 反映该地址是否已收藏。
- **FR-010**: 本特性 MUST NOT 交付：新窗口打开、书签搜索过滤 UI、favicon 抓取、用户重命名展示名、书签排序/分组、顶栏书签栏、导入浏览器书签（留给 014/015 或更后）。
- **FR-011**: 侧栏书签主文案本期 MUST 显示完整规范 URL（过长可裁剪）；精细 tooltip/三态图标增强可与 014 对齐，但 013 至少不得只显示无法识别的空白行。

### Key Entities

- **书签（Bookmark）**：uid、url（规范）、kind（`directory` | `file` | `web`）、可选创建时间。
- **收藏状态（Bookmark State）**：当前地址是否存在于书签集合。

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 用户对有效本地目录点击收藏后，侧栏在 1 秒内出现对应项（本机磁盘）。
- **SC-002**: 再次点击收藏后，侧栏对应项消失且控件回到未收藏态。
- **SC-003**: 从侧栏打开目录/文件/网页收藏，地址栏与内容模式 100% 与目标一致（网页需能力启用）。
- **SC-004**: 同一 URL 反复收藏不会产生重复行。
- **SC-005**: 应用在清空旧 locations 策略下可启动，无崩溃。

## Assumptions

- 采用伞形 §7.4 **清空重建**（非迁移），因早期 locations 非生产承诺数据。
- 「规范 URL」本地侧：优先以绝对本地路径或 `file://` 形式之一为存储键，并在比较前规范化，避免 `/a` 与 `file:///a` 各存一条。
- 网页书签存储为完整 `http`/`https` URL 字符串。
- kind 在收藏时根据当前 `contentKind`/`localMode` 或路径探测写入。
- 014 将增强侧栏图标（含 favicon）、tooltip、搜索；015 新标签打开。
