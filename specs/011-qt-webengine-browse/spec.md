# Feature Specification: Qt 文件壳嵌入式网页浏览

**Feature Branch**: `011-qt-webengine-browse`

**Created**: 2026-11-09

**Status**: Draft

**Input**: User description: "依据 docs/plan/qt-explorer-web-mvp.md 伞形计划第三切片（用户已确认 1A/2A）：在 009 本地导航与 010 多标签之上，为 Qt 文件壳增加最小嵌入式 http(s) 网页浏览——地址栏可输入网址，活动标签按 scheme 在本地文件视图与网页视图间切换；同标签历史可跨越文件与网页；构建以 CMake 开关控制 WebEngine，关闭时仍可编译运行本地文件管理。不做书签、下载管理、证书错误页、扩展等完整浏览器能力；不做远程文件系统。docs/plan 仅作构思参考。"

**语言（宪章《语言与文档规范》）**：用户故事、验收场景、功能需求、成功标准等说明性文字 MUST 使用简体中文；类名、路径、协议等技术标识可保留英文。

**依赖（已交付基线）**：

- [`specs/009-qt-shell-navigation`](../009-qt-shell-navigation/) — 地址栏与本地历史
- [`specs/010-qt-multi-tabs`](../010-qt-multi-tabs/) — 多标签、每标签独立会话

**参考（非授权）**：[`docs/plan/qt-explorer-web-mvp.md`](../../docs/plan/qt-explorer-web-mvp.md) 切片「011-qt-webengine-browse」。

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 在地址栏打开网页 (Priority: P1)

作为用户，我希望在活动标签的地址栏输入 `http` 或 `https` 网址并确认后，内容区显示该网页，地址栏显示对应网址。

**Why this priority**: 网页浏览的最小可感知交付。

**Independent Test**: 在文件壳活动标签输入 `https://example.com` 并确认，验证出现网页内容且地址栏为该 URL。

**Acceptance Scenarios**:

1. **Given** 活动标签正在浏览本地目录，且网页浏览能力已启用，**When** 用户在地址栏输入合法 `https` URL 并确认，**Then** 内容区切换为网页视图并加载该 URL，地址栏显示该 URL。
2. **Given** 用户输入合法 `http` URL 并确认，**Then** 同样以网页视图加载。
3. **Given** 网页浏览能力已启用，**When** 加载过程中或完成后，**Then** 应用不因该次导航而崩溃。

---

### User Story 2 - 同标签在文件与网页间后退/前进 (Priority: P1)

作为用户，我希望在同一标签内先打开本地目录再打开网页后，能用后退回到本地目录，再用前进回到网页，历史连贯。

**Why this priority**: 伞形 MVP 验收明确要求「可后退回同标签内的本地路径历史」。

**Independent Test**: 本地目录 → 打开网页 → 后退 → 前进，验证内容类型与地址栏一致。

**Acceptance Scenarios**:

1. **Given** 活动标签历史中依次有本地目录 A 与网页 U，当前在 U，**When** 用户点击后退，**Then** 回到目录 A 的文件列表，地址栏为 A。
2. **Given** 刚从 U 后退到 A，**When** 用户点击前进，**Then** 回到网页 U。
3. **Given** 当前为网页视图，**When** 用户点击刷新，**Then** 重新加载当前网页 URL，地址栏不变。

---

### User Story 3 - 多标签下网页与文件互不串台 (Priority: P1)

作为用户，我希望一个标签浏览网页、另一个浏览本地目录时，切换标签后各自状态保持独立。

**Why this priority**: 010 已交付多标签独立性，011 必须在混入网页后仍成立。

**Independent Test**: 标签 A 打开网页，标签 B 打开本地目录，来回切换，状态不串。

**Acceptance Scenarios**:

1. **Given** 标签 A 显示网页 U，标签 B 显示目录 P，**When** 用户在 A、B 间切换，**Then** 地址栏与内容区分别对应 U 或 P，互不覆盖。
2. **Given** 在网页标签内导航，**When** 切到文件标签再切回，**Then** 网页标签仍显示离开前的 URL（或等价已加载状态）。

---

### User Story 4 - 无 WebEngine 时降级可用 (Priority: P1)

作为在未安装/未启用 WebEngine 环境构建的开发者或用户，我希望关闭网页能力后仍能编译并使用本地文件管理；若在该模式下输入网址，会得到明确不可用提示而非崩溃。

**Why this priority**: 伞形计划要求跨平台验证公共底座时，无 WebEngine 仍可编过。

**Independent Test**: 以网页能力关闭的构建运行应用，本地浏览可用；地址栏提交 `https://…` 被拒绝并提示。

**Acceptance Scenarios**:

1. **Given** 构建时网页能力关闭，**When** 编译并启动应用，**Then** 本地文件壳（含 009/010 能力）可用。
2. **Given** 网页能力关闭，**When** 用户在地址栏提交 `https` URL，**Then** 不切换为网页视图，给出可理解的不可用提示，当前本地目录不变。

---

### User Story 5 - 网页内链接更新地址栏 (Priority: P2)

作为用户，我希望在网页内点击链接跳转到新页面后，地址栏更新为新 URL，且后退能回到上一页（含回到此前的文件项，若上一历史为文件）。

**Why this priority**: 基本浏览可用性；无此则只能靠地址栏输入换页。

**Independent Test**: 打开含链接的页面，点击链接，地址栏变化；后退回到上一 URL 或文件。

**Acceptance Scenarios**:

1. **Given** 活动标签处于网页视图，**When** 用户点击页内链接导致导航到新 URL，**Then** 地址栏更新为新 URL。
2. **Given** 上述导航已发生，**When** 用户点击后退，**Then** 回到上一历史项（上一网页或本地目录）。

---

### Edge Cases

- 输入既非合法本地路径也非 `http`/`https` 的内容（如 `ftp://`）。
- 网页加载失败（网络错误）：须有可感知反馈，且不崩溃。
- 从网页标签使用侧栏「位置」：应切回该标签的本地文件模式并打开位置根。
- WebEngine 进程崩溃：应用应尽量保持壳可用（最小要求：不静默消失且可提示；具体恢复策略见 plan 内部细节）。

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 在网页浏览能力**启用**时，活动标签地址栏 MUST 接受 `http://` 与 `https://` URL，确认后以嵌入式网页视图加载。
- **FR-002**: 加载网页时，内容区 MUST 显示网页视图而非本地文件列表；地址栏 MUST 显示当前 URL。
- **FR-003**: 同一标签的导航历史 MUST 能包含本地目录项与网页 URL 项；后退/前进 MUST 按统一历史恢复对应内容类型与地址。
- **FR-004**: 刷新在网页模式下 MUST 重新加载当前 URL；在文件模式下 MUST 保持 009 的列表刷新语义。
- **FR-005**: 多标签场景下，各标签的文件/网页状态 MUST 独立（延续 010）。
- **FR-006**: 构建系统 MUST 提供明确开关以启用或关闭网页浏览依赖；关闭时 MUST 仍能完成本地文件壳的编译与运行。
- **FR-007**: 网页能力关闭时，对 `http`/`https` 地址栏提交 MUST 拒绝跳转并给出可理解提示。
- **FR-008**: 网页能力启用时，侧栏选择「位置」MUST 使**活动标签**回到本地文件模式并打开该位置根目录（记入历史）。
- **FR-009**: 本特性 MUST NOT 交付书签、下载管理器、自定义证书错误页、浏览器扩展、远程文件系统。
- **FR-010**: 009/010 在「仅本地、单标签或多标签」场景下的既有行为 MUST 在启用网页能力后对纯本地操作不回归。
- **FR-011**: 网页内导航导致 URL 变化时，地址栏 MUST 同步；该变化 MUST 进入统一历史（与后退/前进一致）。

### Key Entities

- **内容类型（Content Kind）**：`file` 或 `web`，表示活动标签当前内容区模式。
- **历史项（History Entry）**：含内容类型与地址（本地路径或 URL）。
- **网页视图（Web View）**：嵌入式页面渲染区域（启用时存在）。

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 启用网页能力时，用户输入 `https://example.com` 后 5 秒内看到网页内容区（网络正常前提下），地址栏与 URL 一致。
- **SC-002**: 本地目录 → 网页 → 后退 → 前进 的路径上，内容类型与地址栏 100% 与历史一致、无串台。
- **SC-003**: 两标签分别处于网页与本地时切换，100% 不出现地址/内容错配。
- **SC-004**: 关闭网页能力的构建可成功编译；运行时提交 https 被拒绝并提示，本地浏览仍可用。
- **SC-005**: 主路径手工验收无应用崩溃。

## Assumptions

- 第一方验收平台仍为 Linux Qt 文件壳；其它平台以「可关闭 WebEngine 编过 + 本地文件」验证公共底座。
- 「网页能力启用」指构建开关打开且运行时依赖可用；探测不到 WebEngine 时构建可自动降级为关闭并告警（内部细节，须在 plan/quickstart 写明）。
- 默认不实现完整浏览器安全 UI；TLS/网络错误以引擎默认或简短错误提示为可接受下限（非自定义证书页）。
- `ftp://` 及其它非 `http`/`https`/本地路径 scheme：按拒绝并提示处理。
- 不持久化标签/网页会话。
