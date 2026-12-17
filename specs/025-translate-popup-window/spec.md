# 功能规范：独立取词翻译窗口（MTTranslate）

> **语言要求**：本文档面向内部研发团队（含需求、架构、实现与验收），**必须全程使用简体中文编写**；技术标识符、协议名、文件路径、枚举/API 字段名可保留英文。

**Feature Branch**: `025-translate-popup-window`  
**Created**: 2026-12-17  
**Status**: Draft  
**Input**: User description: "作为翻译功能拆分的第二个独立 Feature（025），在 tools/translator 新增独立轻量级 Qt 桌面取词翻译窗口应用 MTTranslate：单窗口竖向默认尺寸（高大于宽），支持始终置顶并按住标题栏拖动、跟随鼠标位置、吸附在 MTProxima 主窗口左侧或右侧（等高）；通过本地 HTTP/JSON 调用 services/translator（024）展示中英双向词典释义；提供本地轻量控制接收端以供外部进程推送查词与窗口位置/显隐指令，并提供窗口内轻量手动查词输入框用于独立测试；界面跟随 MTProxima 的 MTI18n 双语设置同步。"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 独立单窗口展示与中英双向查词 (Priority: P1)

用户可以直接启动 `MTTranslate` 独立窗口应用，或在无外部取词事件时通过窗口内置的轻量手动查词输入框输入英文或中文词汇，窗口向本地 `services/translator` 服务发起查询，并在紧凑的竖向单窗口中清晰展示匹配词条、音标、词典来源与释义文本。

**Why this priority**: 这是取词窗口的核心可见价值与端到端最小可用闭环，验证独立应用构建、竖向窗口形态、`services/translator` HTTP 查词对接以及释义排版渲染均能独立工作。

**Independent Test**: 启动本地 `translator_server` 与 `MTTranslate`，无需启动 `MTProxima` 或 `MTPdf`，在 `MTTranslate` 顶部的轻量输入框中输入英文单词（如 `apple`）或中文词汇（如 `测试`），验证界面在竖向窗口内正确展示音标、词典来源与释义；关闭 `translator_server` 后再次查询，验证界面给出清晰的服务不可用提示且不崩溃。

**Acceptance Scenarios**:

1. **Given** `translator_server` 已在本地 `127.0.0.1` 运行，**When** 用户直接启动 `MTTranslate` 并在窗口输入框中输入英文单词或中文词组并提交查询，**Then** `MTTranslate` 保持单窗口竖向形态（默认高度大于宽度，如 `320×440`，且支持用户拖拽边框调整大小），在内容区展示请求词、匹配词条、音标（如有）、词典来源名称与格式化后的释义文本。
2. **Given** `MTTranslate` 已打开，**When** 用户查询词典中不存在的词条，**Then** 窗口展示“未找到相关释义”的明确空状态提示，不出现空白卡死或异常报错。
3. **Given** 本地 `translator_server` 未启动或端口不可达，**When** 用户在 `MTTranslate` 中发起查词请求，**Then** 窗口在状态区域展示清晰的本地翻译服务未连接/超时提示，并允许用户稍后重试，进程保持稳定运行。

---

### User Story 2 - 三种窗口定位与交互模式 (Priority: P2)

用户可以在 `MTTranslate` 窗口内切换三种窗口定位模式：**自由置顶（Pinned）**、**跟随鼠标（FollowMouse）** 与 **主窗口吸附（DockLeft / DockRight）**。无论处于哪种模式，用户都能以符合桌面词典习惯的方式查看释义，而不会遮挡超出屏幕边界或抢占当前阅读应用的键盘焦点。

**Why this priority**: 跟随鼠标、始终置顶与主窗口左右等高吸附是用户明确要求的核心“取词窗口”形态特征，也是区别于普通翻译网页/主页面板的关键体验。

**Independent Test**: 在独立测试或通过本地控制接口向 `MTTranslate` 推送光标坐标与模拟的 `MTProxima` 主窗口矩形 `anchorRect`，分别切换“自由置顶”“跟随鼠标”“左侧吸附”“右侧吸附”四种状态：验证置顶状态下可按住标题栏拖动；跟随鼠标状态下窗口自动移动至光标附近且不越过屏幕可用区域边界；左右吸附状态下窗口紧贴 `anchorRect` 左侧或右侧边缘且高度与 `anchorRect` 一致。

**Acceptance Scenarios**:

1. **Given** `MTTranslate` 处于 **自由置顶（Pinned）** 模式，**When** 用户按住窗口标题栏拖动并切换其他桌面应用为前台窗口，**Then** `MTTranslate` 窗口位置随拖动更新且始终保持在普通应用窗口之上（Always on Top）。
2. **Given** `MTTranslate` 处于 **跟随鼠标（FollowMouse）** 模式，**When** 外部通过控制接口推送新的鼠标全局坐标 `(x, y)`，**Then** 窗口自动定位到光标旁合适偏移位置（不遮挡光标自身），且当光标靠近屏幕右边缘或下边缘时自动向内翻转/裁剪以完整留在当前屏幕可用工作区内，同时不抢占原前台窗口焦点。
3. **Given** `MTTranslate` 处于 **左侧吸附（DockLeft）** 或 **右侧吸附（DockRight）** 模式，且已接收到 `MTProxima` 主窗口几何信息 `anchorRect (x, y, width, height)`，**When** `MTProxima` 主窗口移动或缩放并同步更新 `anchorRect`，**Then** `MTTranslate` 自动贴合到 `MTProxima` 的左外侧或右外侧边缘，且窗口高度与 `MTProxima` 主窗口高度保持一致（若贴合侧屏幕空间不足，则自动做屏幕边界约束或回退到另一侧）。

---

### User Story 3 - 跨进程轻量控制通道与双语同步 (Priority: P3)

`MTTranslate` 对外暴露轻量的本地进程间控制接口，允许 `MTProxima`、`MTPdf` 或后续特性 3（悬停取词）向其推送查词文本/句子上下文、光标坐标、`MTProxima` 主窗口几何信息以及显隐指令；同时 `MTTranslate` 的标题栏、模式切换控件、状态提示等界面文案遵循 `MTProxima` 的 `MTI18n`（`LanguageManager`）中英文双语设置并支持同步更新。

**Why this priority**: 为后续特性 3（026 悬停取词）提供稳定解耦的跨进程契约，同时满足“新独立应用界面语言跟随 `MTProxima` 设置变化”的既有产品规范。

**Independent Test**: 使用 `curl` 或本地测试脚本向 `MTTranslate` 的本地控制接口发送查词与定位指令，验证窗口自动显示并更新释义与位置；在 `MTProxima` 设置页或通过共享配置将语言在中英文之间切换，验证 `MTTranslate` 界面文案随之切换（支持实时同步或重启后一致）。

**Acceptance Scenarios**:

1. **Given** `MTTranslate` 正在运行并监听本地回环控制端口，**When** 外部进程发送包含待查文本（如 `text` 或 `text` + `cursorOffset`）、光标坐标与窗口显隐指令的本地请求，**Then** `MTTranslate` 立即触发查词并更新窗口显示状态与释义内容。
2. **Given** `MTTranslate` 处于隐藏状态，**When** 外部进程发送显隐控制指令或新的外部查词请求，**Then** 窗口按指令显示或隐藏，且在显示时不强制打断用户的键盘输入上下文。
3. **Given** 用户在 `MTProxima` 中切换界面语言（简体中文 / English），**When** 语言配置变更广播或重启 `MTTranslate` 时，**Then** `MTTranslate` 的标题、模式标签、空状态与错误提示文案全部切换为对应语言。

### Edge Cases

- **Linux Wayland 平台定位限制**: 在 Linux Wayland 会话中，桌面合成器禁止普通客户端直接读取或设置全局绝对屏幕坐标，可能导致跨进程“跟随鼠标”与“紧贴 `MTProxima` 绝对边缘吸附”无法通过全局坐标精确定位。规范要求在此类受限环境中降级为提示用户当前会话不支持全局定位、保留窗口内置查词与置顶/手动拖动能力，而 macOS、Windows 与 Linux X11 下需完整支持三种模式。
- **高频外部推送导致请求乱序或抖动**: 当外部连续快速推送查词指令时，前一次网络请求可能晚于后一次返回。窗口需采用请求序号或取消旧请求机制，仅展示最新一次有效查词结果，避免界面闪烁或以旧覆新。
- **屏幕边缘与多显示器边界**: 在副屏、刘海屏或靠近任务栏/Dock 区域时，窗口坐标计算必须基于目标坐标所在屏幕的 `availableGeometry` 进行裁剪，确保标题栏与关闭/模式按钮始终处于可见可操作范围内。
- **外部进程重复启动单例**: 若用户或外部进程多次启动 `MTTranslate` 可执行文件，应避免在后台拉起多个互相冲突监听同一控制端口的实例（后续实例可激活已有实例或明确退出并提示）。
- **无词典或空查询输入**: 当输入仅包含空白字符或标点符号时，不向 `services/translator` 发送无效网络请求，界面保持当前结果或提示输入有效词条。

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 项目必须在 `tools/translator` 目录下新增独立轻量级 Qt 桌面应用目标 `MTTranslate`，并通过根目录 `CMakeLists.txt` 的 `add_subdirectory` 纳入统一构建（与 `tools/pdf` 架构风格一致）。
- **FR-002**: `MTTranslate` 必须保持单窗口竖向默认尺寸（默认高度大于宽度，如 `320×440`），支持用户调整窗口大小，并包含紧凑标题栏（支持拖动窗口与关闭/隐藏）、模式切换控件、轻量手动查词输入框及释义展示区。
- **FR-003**: `MTTranslate` 必须支持三种窗口定位模式：
  1. `Pinned`（始终置顶，支持按住标题栏自由拖动位置）；
  2. `FollowMouse`（跟随外部传入的鼠标全局坐标定位，自动避让光标并裁剪在当前屏幕可用工作区内，且显示时不抢占前台应用焦点）；
  3. `DockLeft` / `DockRight`（紧贴外部传入的 `MTProxima` 主窗口矩形 `anchorRect` 的左侧或右侧外边缘，且窗口高度与 `anchorRect` 保持一致）。
- **FR-004**: `MTTranslate` 必须通过本地 HTTP/1.1 + JSON（`127.0.0.1`）调用 `services/translator`（024）的查词接口（如 `POST /v1/lookup`）与健康检查接口（`GET /health`），并清晰渲染返回结果中的请求词、匹配词条、音标、词典来源与清洗后的释义内容。
- **FR-005**: 当 `services/translator` 未运行、连接超时或未命中词条时，`MTTranslate` 必须展示明确的中文/英文状态提示（服务未连接、查询超时、未找到释义），不得静默空白或崩溃。
- **FR-006**: `MTTranslate` 必须提供轻量的本地回环控制接收端（`127.0.0.1` 本地 HTTP/JSON 接口或同等级轻量本地 IPC），支持接收外部进程（`MTProxima` / `MTPdf` / 未来特性 3）发送的：查词请求（`word` 或 `text` + `cursorOffset`）、鼠标全局坐标（`cursorX`, `cursorY`）、`MTProxima` 主窗口几何信息（`anchorRect`）、以及窗口显隐指令（`show` / `hide`）。
- **FR-007**: 当短时间内连续收到多个查词请求时，`MTTranslate` 必须确保最终仅渲染最新一次请求的响应结果，避免旧请求晚到覆盖新结果。
- **FR-008**: `MTTranslate` 必须集成项目共享的 `MTI18n`（`common/i18n` 中的 `LanguageManager` 与翻译资源体系），使界面文案默认跟随系统/用户配置并在 `MTProxima` 切换中英文语言时同步生效。
- **FR-009**: `MTTranslate` 的定位策略与窗口行为必须在 macOS 与 Windows 上完整实现，并在 Linux X11 上支持坐标定位；在 Linux Wayland 等禁止客户端设置全局坐标的环境中提供优雅降级与清晰状态说明，不得崩溃。

### Key Entities

- **WindowMode（窗口定位模式）**: 表示 `MTTranslate` 当前的停靠与跟随策略，包含 `Pinned`（置顶自由拖动）、`FollowMouse`（跟随鼠标）、`DockLeft`（吸附在主窗口左侧）与 `DockRight`（吸附在主窗口右侧）。
- **AnchorGeometry（主窗口锚点几何）**: 由 `MTProxima` 同步过来的主窗口全局屏幕坐标与尺寸 `(x, y, width, height)`，用于计算左右等高吸附时的目标窗口矩形。
- **LookupDisplayState（查词展示状态）**: 驱动窗口内容区渲染的状态模型，包含加载态（Loading）、命中结果（Word, Phonetic, DictionaryName, SanitizedDefinition）、未命中态（NotFound）与服务异常态（ServiceUnavailable）。
- **ControlCommand（外部控制指令）**: 外部进程通过本地控制通道推送给 `MTTranslate` 的结构化指令，涵盖查词内容、光标位置、主窗口锚点几何以及显隐/置顶状态切换。

### Out of Scope（明确不包含在本特性范围内）

- 在 `MTProxima` 主窗口（文本、网页、文件列表等）或 `MTPdf` 内容区域中捕获鼠标悬停词句（属于后续特性 3：`026-hover-word-lookup`）。
- 图片内容 OCR 取词。
- MDict `.mdd` 多媒体资源解析或内置完整 `WebEngineView` 富媒体词典排版。
- 接入 `services/magnetic` 进行大语言模型整句翻译（本特性仅对接 `services/translator` 的基础词典与查询接口）。

### Success Criteria *(mandatory)*

- **SC-001**: 在至少 macOS 平台上能够成功编译并独立启动 `MTTranslate` 可执行文件，默认窗口呈竖向布局（初始高度大于宽度），无未定义符号或构建告警阻断。
- **SC-002**: 结合已运行的 `translator_server`，在 `MTTranslate` 中执行英文与中文手动查词以及通过本地控制接口推送外部查词时，均能在 300ms 内完成界面渲染更新（本地回环环境下）。
- **SC-003**: 在单测或集成验证中，三种定位模式（`Pinned` 拖动置顶、`FollowMouse` 含屏幕边界裁剪、`DockLeft`/`DockRight` 与 `anchorRect` 等高贴合）的几何计算与窗口状态行为 100% 符合预期。
- **SC-004**: 断开 `translator_server` 时，`MTTranslate` 在界面上准确展示服务离线提示且进程稳定不崩溃；恢复 `translator_server` 后再次查询即可正常返回释义。
- **SC-005**: 在 `MTProxima` 中切换简体中文与英文语言时，`MTTranslate` 的所有用户可见文案能够准确显示对应语言版本。

### Assumptions

1. `services/translator`（024）已合并在当前代码库中，提供 `127.0.0.1` HTTP/JSON 的 `/health` 与 `/v1/lookup` 接口（默认端口约定将在 `plan.md` 中结合 `services/translator` 源码确认并保持一致）。
2. `common/i18n`（`MTI18n` / `LanguageManager`）与 `MTPdf` 的跨进程语言同步机制已存在，可供 `MTTranslate` 直接复用。
3. 桌面屏幕可用边界与多屏坐标计算基于 Qt `QGuiApplication::screenAt` / `QScreen::availableGeometry` 实现，在 macOS、Windows 与 Linux X11 下具备全局坐标读写能力；Linux Wayland 的系统级限制记录于 Edge Cases 与 FR-009。
