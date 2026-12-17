# 功能规范：`MTProxima` 与 `MTPdf` 内容区悬停取词集成

> **语言要求**：本文档面向内部研发团队（含需求、架构、实现与验收），**必须全程使用简体中文编写**；技术标识符、协议名、文件路径、枚举/API 字段名可保留英文。

**Feature Branch**: `026-hover-word-lookup`  
**Created**: 2026-12-17  
**Status**: Draft  
**Input**: User description: "作为翻译功能拆分的第三个独立 Feature（026），在 MTProxima 与 MTPdf 应用的内容区域接入悬停取词能力：当用户开启悬停取词开关且鼠标划过/悬停在文本预览、文件列表名称、PDF 文本层及网页浏览区时，防抖提取光标下的词/上下文与全局坐标并推送给独立取词窗口 MTTranslate（025），同时同步 MTProxima 主窗口锚点几何以支持左右等高吸附。"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - `MTProxima` 文本预览与文件列表悬停取词 (Priority: P1)

用户在 `MTProxima` 中开启“悬停取词”开关后，将鼠标悬停在文本预览区域（`TextPreviewPane`）或文件列表名称文本上超过防抖间隔（约 `250ms`），系统自动提取光标所在的文本行/片段、`cursorOffset` 与鼠标全局屏幕坐标 `(cursorX, cursorY)`，并通过本地控制接口（`POST http://127.0.0.1:18901/v1/lookup`）推送至 `MTTranslate` 展示中英文释义。

**Why this priority**: 文本预览与文件列表是 `MTProxima` 最基础且跨平台完全可控的原生 Qt Quick 文本内容区，能最快打通从内容区悬停捕获到 `MTTranslate` 弹窗显示的全链路。

**Independent Test**: 启动 `translator_server`、`MTTranslate` 与 `MTProxima`，打开任意中英文文本文件或目录列表并开启悬停取词开关；将鼠标停留在文本中的英文单词或中文词组上方约 250ms，验证 `MTTranslate` 自动展示对应词条释义且不抢占 `MTProxima` 焦点。

**Acceptance Scenarios**:

1. **Given** `MTProxima` 已开启悬停取词且 `MTTranslate` 正在运行，**When** 用户将鼠标悬停在文本预览区的某个英文或中文词上达到防抖阈值，**Then** `MTProxima` 计算该行/段上下文文本及光标字符偏移 `cursorOffset`，携带鼠标全局坐标 `(cursorX, cursorY)` 发送至 `MTTranslate` 并展示释义。
2. **Given** `MTProxima` 处于文件列表视图且已开启悬停取词，**When** 鼠标悬停在文件或文件夹名称文本上达到防抖阈值，**Then** `MTProxima` 提取文件名文本与光标偏移并推送查词，快速划过多个文件行时不触发中间无效查询。
3. **Given** 鼠标悬停在同一个词的相邻像素微动但未离开该词，**When** 防抖计时再次触发，**Then** 系统对相同查询键做去重抑制，不重复向 `MTTranslate` 发送冗余请求。

---

### User Story 2 - PDF 内容区与网页浏览区悬停取词 (Priority: P2)

用户在 `MTPdf`（含独立窗口与 `MTProxima` 内嵌 PDF 预览面板）或 `MTProxima` 内嵌网页浏览区（`WebEngineView`）中开启悬停取词后，将鼠标悬停在可选文本上即可自动捕获文本与光标偏移并推送至 `MTTranslate`；遇到无文本层的扫描版 PDF、跨域受限网页或非文本空白区域时静默跳过。

**Why this priority**: PDF 阅读与网页浏览是用户除本地文件外的核心阅读场景，也是此前沟通中明确要求纳入“内容区域文本取词”的重要部分。

**Independent Test**: 分别打开包含可复制文本层的 PDF（在 `MTPdf` 独立窗口与 `MTProxima` 内嵌预览中）及包含英文/中文段落的本地或在线网页（在 `MTProxima` 网页标签中），开启悬停取词并将鼠标停留在正文词汇上，验证 `MTTranslate` 展示正确释义；切换到纯图片/无文本层扫描 PDF 或空白背景时，验证无报错弹窗且主界面流畅。

**Acceptance Scenarios**:

1. **Given** 在 `MTPdf` 独立窗口或 `MTProxima` 内嵌 PDF 预览中打开含文本层的 PDF 且开启悬停取词，**When** 鼠标悬停在 PDF 正文词汇上超过防抖阈值，**Then** 提取当前命中文本块及对应偏移位置与鼠标全局坐标并推送给 `MTTranslate`。
2. **Given** 在 `MTProxima` 网页浏览区加载网页且开启悬停取词，**When** 鼠标悬停在网页正文文本节点上超过防抖阈值，**Then** 安全提取光标处文本及字符偏移并推送给 `MTTranslate`。
3. **Given** 打开无文本层的扫描版 PDF、图片预览或网页非文本空白/受限框架，**When** 鼠标悬停其上，**Then** 悬停取词器静默忽略，不产生错误提示或脚本异常。

---

### User Story 3 - 取词开关、`MTTranslate` 自动拉起与主窗口吸附同步 (Priority: P3)

用户可在 `MTProxima` 与 `MTPdf` 工具栏便捷开启或关闭“悬停取词”开关（默认关闭，界面文案跟随 `MTI18n` 双语同步）。开启开关时若检测到 `MTTranslate` 尚未运行，系统自动尝试拉起同构建目录下的 `MTTranslate`；关闭开关时自动通知 `MTTranslate` 隐藏窗口。此外，当 `MTProxima` 主窗口移动或改变大小时，节流同步自身几何矩形 `anchorRect` 至 `MTTranslate`，保证左右等高吸附体验连贯。

**Why this priority**: 提供零手工配置的开关体验与吸附联动闭环，避免用户在日常浏览文件时被意外弹窗打扰，同时省去手动启动/对齐多个进程的繁琐。

**Independent Test**: 未提前手动启动 `MTTranslate` 时，在 `MTProxima` 中点击开启悬停取词，验证 `MTTranslate` 被自动拉起（或若可执行文件不存在时安全降级不影响主窗口）；拖动或缩放 `MTProxima` 主窗口，验证当 `MTTranslate` 处于 `DockLeft` / `DockRight` 模式时随主窗口同步移动并保持等高；关闭取词开关后验证 `MTTranslate` 收到隐藏指令。

**Acceptance Scenarios**:

1. **Given** 悬停取词开关默认处于关闭状态，**When** 用户未开启开关并在内容区移动鼠标，**Then** 不触发任何后台取词请求或弹窗。
2. **Given** `MTTranslate` 尚未启动，**When** 用户在 `MTProxima` 或 `MTPdf` 中开启悬停取词开关，**Then** 系统探测 `127.0.0.1:18901/health` 不可达后自动在后台尝试拉起同级可执行目录的 `MTTranslate`（且若 `translator_server` 未运行，由 `MTTranslate` 展示离线提示，不阻塞主窗口）。
3. **Given** `MTProxima` 主窗口正在移动或调整大小且悬停取词处于开启状态，**When** 主窗口几何变化停止或触发节流周期（约 `50ms`），**Then** `MTProxima` 通过 `POST /v1/anchor` 同步最新 `anchorRect` 至 `MTTranslate`。
4. **Given** 悬停取词已开启，**When** 用户再次点击关闭悬停取词开关，**Then** 立即停止悬停捕获计时并发送 `POST /v1/hide` 隐藏 `MTTranslate` 窗口。

### Edge Cases

- **快速划过防抖与重复词去重**: 鼠标连续划过大量文本时，每次移动重置防抖定时器，仅在悬停稳定超过防抖阈值后发起一次提取与推送；同一位置同一查询键不重复发送。
- **空白、纯标点与非文本控件**: 光标落于空白行、缩进空白、纯标点符号、滚动条或图片区域时直接跳过，不向 `MTTranslate` 发送无效请求。
- **窗口失去焦点或最小化**: 当 `MTProxima` 或 `MTPdf` 最小化、隐藏或开关关闭时，立即取消待执行的防抖请求。
- **外部进程不可达或拉起失败**: 若 `MTTranslate` 未运行且自动拉起失败（如缺失可执行文件），主应用仅记录诊断日志并保持正常浏览功能，绝不卡死或弹窗阻断用户操作。
- **Linux Wayland 平台限制**: 在 Wayland 会话下，主应用仍可正常捕获内容区文本与相对位置并推送查词，但无法保证全局坐标跟随与吸附对齐（由 `MTTranslate` 既有 Wayland 降级提示承担说明）。

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 项目必须提供供 `MTProxima` 与 `MTPdf` 共同复用的轻量级悬停取词客户端与协调模块（防抖、同词去重、通过本地 HTTP `127.0.0.1:18901` 推送 `/v1/lookup`、`/v1/anchor`、`/v1/hide`、`/health` 探测与自动拉起 `MTTranslate`）。
- **FR-002**: `MTProxima` 文本预览区必须支持悬停取词：在开启开关且鼠标悬停超防抖阈值后，将鼠标视图坐标映射为文本光标位置，提取所在行/上下文 `text` 与 `cursorOffset` 及全局屏幕坐标 `(cursorX, cursorY)` 并推送。
- **FR-003**: `MTProxima` 文件列表区必须支持悬停取词：在开启开关且鼠标悬停于文件名文本上超防抖阈值后，提取文件名与光标字符偏移及全局坐标并推送。
- **FR-004**: `MTPdf`（含独立窗口与内嵌预览）必须在底层 `Qt6::Pdf` 存在文本层时支持悬停取词：根据鼠标所在页码及页内点坐标提取邻近文本与光标偏移并推送；无文本层时静默跳过。
- **FR-005**: `MTProxima` 网页浏览区（仅在启用 `Qt WebEngine` 的构建中）必须支持悬停取词：在开启开关且鼠标悬停网页文本节点上时提取上下文文本、光标偏移与全局坐标并推送；跨域受限或非文本节点静默跳过。
- **FR-006**: `MTProxima` 与 `MTPdf` 工具栏/顶栏必须提供“悬停取词”开关控件（默认关闭），按钮文案、提示与状态信息接入 `MTI18n`（`common/i18n/translations/proxima_en_US.ts`）中英文双语体系。
- **FR-007**: `MTProxima` 主窗口移动、改变尺寸或开启取词开关时，必须以节流方式（约 `50ms`）将主窗口全局矩形 `anchorRect (x, y, width, height)` 同步至 `MTTranslate` 的 `POST /v1/anchor` 接口。
- **FR-008**: 关闭悬停取词开关时，必须立即取消未触发的防抖任务并向 `MTTranslate` 发送 `POST /v1/hide`；`MTTranslate` 不可达或拉起失败时，所有网络请求必须异步非阻塞且不影响主应用稳定性。

### Key Entities

- **ContentSourceType（内容源类型）**: 标识触发悬停取词的内容区域类型：`Text`（文本预览）、`FileList`（文件列表）、`Pdf`（PDF 文档）、`Web`（网页浏览）。
- **HoverCaptureContext（悬停捕获上下文）**: 一次有效悬停捕获产生的数据载荷，包含 `text`（上下文文本）、`cursorOffset`（字符偏移）、`cursorX` / `cursorY`（全局屏幕坐标）及 `sourceType`。
- **HoverLookupState（悬停取词会话状态）**: 维护开关状态 `enabled`、防抖定时器状态、最近一次已发送查询键 `lastQueryKey`（用于去重）以及最近一次同步的 `lastAnchorRect`。

### Out of Scope（明确不包含在本特性范围内）

- 图片文件或扫描版 PDF 图像的 OCR 文字识别取词。
- 跨操作系统其他第三方应用（如外部浏览器、系统桌面）的全局取词或系统辅助功能 Hook。
- 修改 `services/translator`（024）词典协议或 `MTTranslate`（025）窗口核心定位模型。
- 接入 `services/magnetic` 进行大语言模型整句翻译。

### Success Criteria *(mandatory)*

- **SC-001**: 在 macOS 上成功编译 `MTProxima`、`MTPdf` 及悬停取词相关共享模块与单元测试目标，无构建失败或阻断告警。
- **SC-002**: 无头单元测试覆盖防抖触发、同词去重抑制、空白/纯标点过滤、`anchorRect` 节流同步与 `MTTranslate` HTTP 客户端交互，测试 100% 通过。
- **SC-003**: 在开启悬停取词开关时，`MTProxima` 文本预览、文件列表、网页浏览及 `MTPdf` 含文本层 PDF 四类内容区均能稳定提取词句并在 `MTTranslate` 中展示释义。
- **SC-004**: 移动或缩放 `MTProxima` 主窗口时，处于 `DockLeft` / `DockRight` 模式的 `MTTranslate` 能够流畅跟随贴合且保持等高。
- **SC-005**: 当 `MTTranslate` 或 `translator_server` 未运行、或者遇到无文本层 PDF/非文本区域时，`MTProxima` 与 `MTPdf` 保持流畅响应，不出现卡顿、报错弹窗或崩溃。

### Assumptions

1. `MTTranslate`（025）已提供 `127.0.0.1:18901` 的 `GET /health`、`POST /v1/lookup`、`POST /v1/anchor` 与 `POST /v1/hide` 接口；`services/translator`（024）支持接收 `text` + `cursorOffset` 并完成中英分词与最大匹配。
2. 默认悬停取词开关为关闭状态，避免未启用翻译需求时干扰文件浏览与文本阅读；默认悬停防抖时间为 `250ms`，锚点几何同步节流为 `50ms`。
3. `MTPdf` 依赖 `Qt6::Pdf` 提取页面文本；`MTProxima` 网页区依赖 `Qt6::WebEngineQuick`（仅在 `PROXIMA_ENABLE_WEBENGINE` 开启时启用网页取词脚本）。
