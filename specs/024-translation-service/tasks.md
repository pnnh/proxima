# Tasks: 本地翻译与词典服务（services/translator）

**Input**: Design documents from `/specs/024-translation-service/`

**Prerequisites**: [plan.md](./plan.md), [spec.md](./spec.md), [research.md](./research.md), [data-model.md](./data-model.md), [contracts/translator-http-contract.md](./contracts/translator-http-contract.md), [quickstart.md](./quickstart.md)

**Tests**: 本特性包含纯 C++23 核心词典解析、最大匹配与 HTTP 接口单元测试（`translator_tests`），接入 CTest 自动验证。

**语言（宪章《语言与文档规范》）**：任务描述 MUST 使用简体中文；文件路径、符号名、命令可保留英文。

**Organization**: 任务按用户故事（US1、US2、US3）分组，确保每个故事均可独立实现与独立验收。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（涉及不同文件、无未完成前置依赖）
- **[Story]**: 任务所属用户故事（`[US1]`、`[US2]`、`[US3]`）
- 每条任务均包含精确的仓库相对文件路径

---

## Phase 1: Setup（共享基础设施）

**Purpose**: 建立 `services/translator` 目录骨架与根 CMake 构建接入。

- [x] T001 创建目录结构：`services/translator/core`、`services/translator/dict/sqlite`、`services/translator/dict/mdx`、`services/translator/server`、`services/translator/tests`
- [x] T002 编写 `services/translator/CMakeLists.txt`，配置 `workflow`、`nlohmann_json`、`unofficial-sqlite3`、`ZLIB`、`spdlog` 依赖，定义 `translator_core` 静态库、`translator_server` 可执行目标与 `translator_tests`（接入 CTest）
- [x] T003 更新根目录 `CMakeLists.txt`，在 `add_subdirectory(services/vulcan)` 之后添加 `add_subdirectory(services/translator)`

---

## Phase 2: Foundational（阻塞性核心类型与接口抽象）

**Purpose**: 定义所有后端与服务端共用的数据结构、词典接口与 HTML 清洗工具。

**⚠️ CRITICAL**: 所有用户故事均依赖本阶段完成后方可开展。

- [x] T004 [P] 创建核心数据结构 `services/translator/core/types.h`（定义 `ServerConfig`、`DictionaryInfo`、`LookupEntry`、`LookupRequest`、`LookupResponse`、`TranslateRequest`、`TranslateResponse`）
- [x] T005 [P] 创建词典后端纯虚接口 `services/translator/dict/dictionary_backend.h`（`IDictionaryBackend`：`info()`、`load()`、`lookupExact()`、`hasWord()`）
- [x] T006 [P] 实现基础 HTML 清洗工具 `services/translator/core/html_sanitizer.h` 与 `services/translator/core/html_sanitizer.cpp`（剥离 `<script>`/`<style>`、块级标签转换行、去标签及常见 HTML 实体解码）

**Checkpoint**: 基础类型与后端抽象就绪，各用户故事可独立推进。

---

## Phase 3: User Story 1 - 本地 HTTP/JSON 翻译服务启动与健康检查 (Priority: P1) 🎯 MVP

**Goal**: 实现仅监听 `127.0.0.1` 的 HTTP/1.1 + JSON 服务端与命令行入口，支持 `/health`、`/v1/dictionaries`、`/v1/lookup` 与 `/v1/translate` 路由分发及规范错误响应。

**Independent Test**: 启动 `translator_server` 后，使用 `curl` 请求 `/health` 与 `/v1/dictionaries`，验证服务仅监听 `127.0.0.1` 并返回合法 JSON。

### Implementation for User Story 1

- [x] T007 [US1] 实现基于 `WFHttpServer` 的 HTTP/1.1 服务端 `services/translator/server/http_server.h` 与 `services/translator/server/http_server.cpp`：仅绑定 `127.0.0.1`（支持 `--port 0` 并获取实际监听端口），实现 `GET /health`、`GET /v1/dictionaries`、`POST /v1/lookup`、`POST /v1/translate` 路由分发及 400/404/405 JSON 错误响应
- [x] T008 [US1] 实现服务端入口 `services/translator/server/main.cpp`：解析命令行参数（`--port`、`--dict`、`--dict-dir`、`--help`），初始化 `DictionaryManager` 与 `HttpServer`，监听端口并处理优雅退出信号（`SIGINT`/`SIGTERM`）及端口占用非零退出码

**Checkpoint**: User Story 1（本地 HTTP 服务骨架）可独立编译并运行健康检查。

---

## Phase 4: User Story 2 - MDict `.mdx` 与 SQLite 词典加载及中英双向查词 (Priority: P1)

**Goal**: 实现 MDict `.mdx` 与 SQLite（ECDICT 兼容）词典解析引擎及多词典管理器，支持中英双向查词、英文大小写不敏感、按需块解压与 `@LINK=` 防循环重定向。

**Independent Test**: 加载测试用 SQLite 与 `.mdx` 词典，通过 `curl` 或单元测试验证中英文精确查词、大小写不敏感、`@LINK=` 重定向及损坏词典容错跳过。

### Implementation for User Story 2

- [x] T009 [P] [US2] 实现轻量标准 RIPEMD-128 摘要工具 `services/translator/dict/mdx/ripemd128.h` 与 `services/translator/dict/mdx/ripemd128.cpp`（用于 MDict v2.0 索引块解密）
- [x] T010 [P] [US2] 实现 SQLite（ECDICT 兼容）只读词典后端 `services/translator/dict/sqlite/sqlite_dictionary.h` 与 `services/translator/dict/sqlite/sqlite_dictionary.cpp`（`SQLITE_OPEN_READONLY`，支持 `stardict` 表 `COLLATE NOCASE` 查词与 `hasWord` 探测）
- [x] T011 [US2] 实现 MDict `.mdx` 解析器 `services/translator/dict/mdx/mdx_dictionary.h` 与 `services/translator/dict/mdx/mdx_dictionary.cpp`（支持 v1.2/v2.0 UTF-16LE XML 头、UTF-8/UTF-16 编码、无压缩与 zlib 压缩、LZO 明确报错、`Encrypted=0/2` 解密、按需 record block 解压、`@LINK=` 最大深度 8 防循环及 `HtmlSanitizer` 清洗）
- [x] T012 [US2] 实现多词典管理器 `services/translator/dict/dictionary_manager.h` 与 `services/translator/dict/dictionary_manager.cpp`（按扩展名分派 `.mdx` / SQLite、目录扫描、损坏词典容错跳过并记录错误、按顺序聚合 `lookupExact` 与跨词典 `hasWord`）

**Checkpoint**: User Story 2 完成，`translator_server` 具备完整的多词典加载与中英双向查词能力。

---

## Phase 5: User Story 3 - 悬停上下文取词（含中文最大匹配）与整句翻译接口预留 (Priority: P2)

**Goal**: 实现 `{ text, cursorOffset }` 上下文光标取词（含中文最大匹配）并完成 `ITranslationProvider` 整句翻译抽象预留（为后续接入 `services/magnetic` 铺路）。

**Independent Test**: 向 `/v1/lookup` 发送带 `cursorOffset` 的中英文段落验证英文单词提取与中文最大匹配；向 `/v1/translate` 发送段落验证返回 `provider_unavailable` 结构化响应。

### Implementation for User Story 3

- [x] T013 [P] [US3] 实现 UTF-8 上下文光标取词器 `services/translator/core/word_extractor.h` 与 `services/translator/core/word_extractor.cpp`（Unicode 码点越界校验、英文单词边界提取含 `'`/`-`、中文覆盖光标最大匹配上限 12 码点及单字回退）
- [x] T014 [P] [US3] 创建整句翻译 Provider 抽象 `services/translator/core/translation_provider.h`（定义 `ITranslationProvider` 接口与返回 `provider_unavailable` 的默认 `NullTranslationProvider`，供后续接入 `services/magnetic`）

**Checkpoint**: User Story 3 完成，所有核心功能（US1–US3）均已闭环。

---

## Phase 6: Polish & 自动化测试验证

**Purpose**: 编写全面单元测试并完成构建、CTest 与 `curl` 端到端验收。

- [x] T015 编写单元测试 `services/translator/tests/translator_tests.cpp`（覆盖 SQLite 查词、最小 `.mdx` 样本与 `@LINK=` 防循环、HTML 清洗、中英文上下文最大匹配、损坏词典容错与 HTTP 端到端接口）
- [x] T016 执行 `cmake --preset macos`、`cmake --build /Users/Larry/Projects/PROXIMA/proxima/build/macos --config Debug --target translator_server translator_tests` 与 `ctest -R translator -V --build-config Debug` 确认全部编译与测试通过，并用 `curl` 验证 `quickstart.md` 核心端点

---

## Dependencies & Execution Order

### Phase Dependencies

1. **Setup (Phase 1)**: 无前置依赖 — 立即开始。
2. **Foundational (Phase 2)**: 依赖 Setup 完成 — 阻塞所有后续用户故事。
3. **User Story 1 (Phase 3, P1)**、**User Story 2 (Phase 4, P1)** 与 **User Story 3 (Phase 5, P2)**: 均依赖 Phase 2 完成；其中 `T007`（HTTP 服务）在接入 `DictionaryManager`、`WordExtractor` 与 `ITranslationProvider` 后完成全路由联调。
4. **Polish (Phase 6)**: 依赖 US1–US3 全部完成。

---

## Parallel Execution Examples

- **Phase 2 并行组**：`T004`（`types.h`）、`T005`（`dictionary_backend.h`）与 `T006`（`html_sanitizer.*`）可同时编写。
- **User Story 2 并行组**：`T009`（`ripemd128.*`）与 `T010`（`sqlite_dictionary.*`）无文件冲突，可并行开发。
- **User Story 3 并行组**：`T013`（`word_extractor.*`）与 `T014`（`translation_provider.h`）可同时编写。

---

## Implementation Strategy

### MVP First（核心服务与词典查词闭环）

1. 完成 **Phase 1 (Setup)** 与 **Phase 2 (Foundational)**。
2. 完成 **Phase 3 (US1)** 与 **Phase 4 (US2)**，形成可启动、可查 `.mdx`/SQLite 词典的本地 HTTP 服务。
3. 完成 **Phase 5 (US3)** 与 **Phase 6**，通过 CTest 单元测试与 `curl` 实测验收全功能。
