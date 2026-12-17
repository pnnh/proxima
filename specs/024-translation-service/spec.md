# Feature Specification: 本地翻译与词典服务（services/translator）

**Feature Branch**: `024-translation-service`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "在 services 目录新增名为 translator 的翻译服务，通过根目录 CMakeLists.txt 的 add_subdirectory 纳入构建。支持中英文双向查词与翻译；首版专注本地词典查词，支持解析 MDict .mdx 词典文件（纯 HTML 清洗/基础渲染，暂不解析 .mdd）与 SQLite（ECDICT 兼容）词典，同时抽象整句/段落翻译 Provider 接口预留后续接入 services/magnetic。对外统一使用本地 HTTP/1.1 + JSON（127.0.0.1），生产与开发测试共用一套协议。"

**语言（宪章《语言与文档规范》）**：用户故事、验收场景、功能需求、成功标准等说明性文字 MUST 使用简体中文；类名、路径、协议等技术标识可保留英文。

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 本地 HTTP/JSON 翻译服务启动与健康检查 (Priority: P1)

作为桌面端客户端（以及开发调试人员），可以在本地启动 `services/translator` 后台服务；服务仅监听本机回环地址 `127.0.0.1`，并通过标准的 HTTP/1.1 + JSON 接口提供健康检查与已加载词典状态查询，无需复杂的 RPC 生成代码即可直接通过 `curl` 或 HTTP 客户端调试与调用。

**Why this priority**: 服务进程生命周期与统一本地 HTTP/JSON 通信管道是词典加载、查词与后续取词窗口调用的基础骨架。

**Independent Test**: 启动 `translator` 可执行程序（指定端口与词典路径），通过 `curl` 请求健康检查与词典状态接口，验证服务仅绑定 `127.0.0.1` 且返回正确的 JSON 状态。

**Acceptance Scenarios**:

1. **Given** 用户或主程序在本地启动 `translator` 服务，**When** 指定监听端口与词典文件（或词典目录），**Then** 服务成功启动并仅监听 `127.0.0.1` 回环地址。
2. **Given** 服务正在运行，**When** 客户端请求 `GET /health`，**Then** 服务返回 HTTP 200 及包含服务就绪状态的 JSON 响应。
3. **Given** 服务启动时传入了多本本地词典路径，**When** 客户端请求 `GET /v1/dictionaries`，**Then** 服务返回每本词典的名称、格式（`mdx` / `sqlite`）、加载状态及（若加载失败时的）错误原因。

---

### User Story 2 - MDict `.mdx` 与 SQLite 词典加载及中英双向查词 (Priority: P1)

`translator` 服务支持加载用户提供的 MDict `.mdx` 词典文件与轻量 SQLite（ECDICT 兼容结构）词典文件，支持中英双向单词/词组精确查询（英文不区分大小写），并对 `.mdx` 词条中的 HTML 进行基础清洗后返回清晰可读的释义内容。

**Why this priority**: 中英双向本地词典查词是翻译服务的核心能力，且同时支持 `.mdx` 与 SQLite 便于开发测试与实际使用。

**Independent Test**: 加载测试用 `.mdx` 与 SQLite 词典，通过 `curl` 发送中英文单词/词组查询请求，验证命中词条、音标/释义文本、`@LINK=` 重定向解析及未命中提示均符合预期。

**Acceptance Scenarios**:

1. **Given** 服务已加载有效 MDict `.mdx` 词典（含 v1.2/v2.0、zlib 压缩及 `@LINK=` 重定向），**When** 客户端查询某个英文或中文词条（包括大小写变体），**Then** 服务正确解析重定向并清洗词条 HTML，返回可读释义、词头与词典来源。
2. **Given** 服务已加载 SQLite（ECDICT 兼容表结构）词典，**When** 客户端查询其中包含的中英文词条，**Then** 服务返回对应音标、释义与来源词典信息。
3. **Given** 服务同时加载了多本词典，**When** 客户端查询一个词条，**Then** 服务按词典顺序聚合返回所有命中的释义条目；若均未命中，返回明确的未命中结果（非 HTTP 500 崩溃）。

---

### User Story 3 - 悬停上下文取词（含中文最大匹配）与整句翻译接口预留 (Priority: P2)

查词接口支持接收鼠标悬停场景的上下文片段与光标偏移（`{ text, cursorOffset }`），自动从英文或无空格中文段落中定位并切出光标下的词汇进行查询；同时服务提供统一的整句/段落翻译接口与内部 Provider 抽象，在首版尚未接入具体大模型后端时返回明确的结构化未配置状态，为后续接入 `services/magnetic` 留出标准扩展点。

**Why this priority**: 上下文光标取词直接支撑后续取词窗口与各内容区悬停查词需求，而 Provider 抽象确保后续无缝接入 `magnetic` 整句翻译而不破坏既有 HTTP 协议。

**Independent Test**: 向查词接口发送包含中英文混合段落及不同 `cursorOffset` 的请求，验证英文单词提取与中文最长词条匹配效果；向整句翻译接口发送段落，验证返回明确的 `provider_unavailable` 结构化 JSON。

**Acceptance Scenarios**:

1. **Given** 客户端发送包含英文句子与落在某单词内部的光标位置 `cursorOffset`，**When** 调用查词接口，**Then** 服务提取覆盖该光标位置的完整英文单词并返回查词结果与 `matchedWord`。
2. **Given** 客户端发送包含无空格中文短语与某光标位置 `cursorOffset` 的请求，**When** 调用查词接口，**Then** 服务基于已加载词典执行覆盖光标位置的最大匹配，命中如“资源管理器”而非仅单字“资”或“源”。
3. **Given** 客户端调用整句/段落翻译接口 `POST /v1/translate`，**When** 首版尚未配置或启用外部/本地翻译模型（如 `magnetic`），**Then** 服务返回清晰的 JSON 状态（如 `status: "provider_unavailable"` 及说明文案）而不崩溃。

---

### Edge Cases

- 当传入的 `.mdx` 或 `.sqlite`/`.db` 文件不存在、无读取权限、头部校验失败或格式损坏时，服务不应崩溃，应记录错误并跳过该词典，且在 `/v1/dictionaries` 中体现失败状态。
- 当 `.mdx` 词条中存在循环 `@LINK=` 重定向（例如 A → B → A）时，服务必须限制最大重定向深度（如 8 层）并安全终止，避免死循环或栈溢出。
- 当 HTTP 请求体不是合法 JSON、缺少必要字段、查询文本为空或 `cursorOffset` 超出文本范围时，服务应返回 HTTP 400 与结构化错误 JSON，进程保持稳定。
- 当指定监听端口已被其他进程占用时，服务应输出清晰错误日志并以非零退出码退出；支持通过 `--port 0` 自动分配可用端口。

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 系统 MUST 在 `services/translator` 目录下新增独立翻译服务目标，并通过根目录 `CMakeLists.txt` 的 `add_subdirectory(services/translator)` 纳入构建，支持 Linux、macOS 与 Windows 三端。
- **FR-002**: 服务 MUST 仅监听本机回环地址 `127.0.0.1`，对外统一提供 HTTP/1.1 + JSON 接口（生产与开发测试共用同一套协议），支持通过命令行参数配置监听端口与词典路径。
- **FR-003**: 服务 MUST 提供健康检查端点（`GET /health`）与已加载词典状态查询端点（`GET /v1/dictionaries`）。
- **FR-004**: 服务 MUST 抽象统一的词典后端接口，支持同时挂载多本本地词典并按顺序聚合查词结果。
- **FR-005**: 服务 MUST 支持解析用户提供的 MDict `.mdx` 词典文件（含常见 UTF-8 / UTF-16 编码、zlib 等常见压缩块与防循环 `@LINK=` 重定向），首版对 HTML 正文做基础安全清洗输出可读文本，不解析 `.mdd` 音视频/图片资源包。
- **FR-006**: 服务 MUST 支持加载 SQLite（ECDICT 兼容结构）词典文件，便于开发测试与未导入 `.mdx` 时的兜底查词。
- **FR-007**: 服务 MUST 提供中英双向查词接口（`POST /v1/lookup`），支持直接按词头查询（`word`）及英文大小写不敏感匹配。
- **FR-008**: 查词接口 MUST 支持上下文光标取词（`text` + `cursorOffset`）：英文提取光标位置所在完整单词；中文基于已加载词典执行覆盖光标位置的最大匹配算法并返回实际命中的 `matchedWord` 与释义。
- **FR-009**: 服务 MUST 抽象整句/段落翻译 Provider 接口并提供统一翻译端点（`POST /v1/translate`）；首版暂不接入具体模型后端，在无可用 Provider 时返回明确的结构化未配置响应（为后续接入 `services/magnetic` 预留）。
- **FR-010**: 对损坏词典、非法 JSON、空输入、`cursorOffset` 越界、端口占用等异常，服务 MUST 返回明确的结构化错误且不崩溃。

### Key Entities

- **词典信息（`DictionaryInfo`）**: 描述单本已挂载词典的元数据，包括唯一标识、显示名称、格式（`mdx` | `sqlite`）、文件路径、加载状态（`loaded` | `error`）及错误描述。
- **查词条目（`LookupEntry`）**: 描述单条命中的词典释义，包括词头（`headword`）、音标（若有）、清洗后的可读释义文本、原始/精简片段及来源词典名称。
- **上下文查词请求/响应（`LookupRequest` / `LookupResponse`）**: 支持直接查词或 `{ text, cursorOffset }` 悬停取词；响应包含实际匹配词（`matchedWord`）、是否命中（`found`）及 `entries` 列表。
- **整句翻译请求/响应（`TranslateRequest` / `TranslateResponse`）**: 包含原文（`text`）、源/目标语言（可选 `auto`/`zh`/`en`）、状态（`ok` | `provider_unavailable`）、译文及提示说明。

### Out of Scope

- 独立桌面取词/翻译窗口 UI 应用（归属后续 Feature 2：`025-translate-popup-window`）。
- `MTProxima` 与 `MTPdf` 各内容区（文本、文件列表、PDF、网页）的悬停取词事件接入（归属后续 Feature 3：`026-hover-word-lookup`）。
- 图片内文字 OCR 取词。
- MDict `.mdd` 媒体资源包解析与完整浏览器级 HTML/CSS/JS 渲染。
- `services/magnetic`（`llama.cpp`）或在线翻译 API 的具体整句翻译接入实现（本特性仅完成接口预留）。
- 在仓库中打包受版权保护的第三方 `.mdx` 词典文件。

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 在 Linux、macOS、Windows 三端通过根 CMake 构建后均能生成 `translator` 服务可执行程序，且仅监听 `127.0.0.1` 回环地址。
- **SC-002**: 通过 `curl` 等标准 HTTP 客户端调用 `/health`、`/v1/dictionaries`、`/v1/lookup`、`/v1/translate`，100% 返回符合契约的合法 JSON 响应。
- **SC-003**: 加载有效的 `.mdx` 与 SQLite 词典后，中英双向查词与常见英文大小写变体查询准确率 100%，单次本地查词响应耗时在常规桌面环境下低于 50ms。
- **SC-004**: 传入带 `{ text, cursorOffset }` 的中英文上下文片段时，能准确切出英文单词并对无空格中文执行覆盖光标的最大匹配词条查询。
- **SC-005**: 面对损坏词典、循环 `@LINK=`、非法 JSON 或越界偏移量，服务 0 崩溃并返回结构化错误。

## Assumptions

- 仓库 `vcpkg.json` 已内置 `sqlite3`、`zlib`、`nlohmann-json`、`spdlog`、`workflow` 等基础依赖（已由当前仓库 `vcpkg.json` 核实）。
- MDict `.mdx` 遵循社区公开的逆向格式规范，用户将自行导入合法持有的 `.mdx` 词典文件；首版不解析 `.mdd`。
- 完整取词翻译体系按 3 个独立 Feature 推进，本规范仅交付 Feature 1（`services/translator` 后台服务）。
