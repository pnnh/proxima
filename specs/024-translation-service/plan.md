# Implementation Plan: 本地翻译与词典服务（services/translator）

**Branch**: `024-translation-service` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/024-translation-service/spec.md`

## Summary

在 `services/translator` 目录下实现跨平台 C++23 本地翻译与词典后台服务（`translator_server`），并通过根目录 `CMakeLists.txt` 的 `add_subdirectory(services/translator)` 纳入构建。服务复用仓库既有依赖（`workflow` `WFHttpServer`、`nlohmann_json`、`unofficial-sqlite3`、`zlib`、`spdlog`），仅监听 `127.0.0.1` 回环地址，对外统一提供 HTTP/1.1 + JSON 接口（`/health`、`/v1/dictionaries`、`/v1/lookup`、`/v1/translate`）。核心词典引擎抽象 `IDictionaryBackend` 与 `DictionaryManager`，支持用户导入的 MDict `.mdx`（v1.2/v2.0、zlib 压缩、RIPEMD-128 索引解密、`@LINK=` 防循环重定向及 HTML 基础清洗）与 SQLite（ECDICT 兼容表结构），支持中英文上下文光标取词（英文单词边界提取 + 中文最大匹配），并抽象 `ITranslationProvider` 为后续接入 `services/magnetic` 整句翻译预留扩展点。

## Technical Context

**Language/Version**: C++23（不依赖 Qt，与 `services/magnetic`、`services/vulcan` 保持一致的纯 C++ 服务架构）  
**Primary Dependencies**: `workflow`（`WFHttpServer`）、`nlohmann_json`、`unofficial-sqlite3`、`ZLIB::ZLIB`、`spdlog`（全部已在 `vcpkg.json` 中就绪）  
**Storage**: 本地只读词典文件（用户提供的 `.mdx` 与 `.sqlite`/`.db`），服务本身无写盘数据库  
**Testing**: CTest C++ 单元测试（`translator_tests`：`.mdx` 解析与 `@LINK=` 防循环、SQLite 查询、HTML 清洗、中文最大匹配、HTTP 接口端到端）+ [quickstart.md](./quickstart.md) `curl` 验证  
**Target Platform**: Linux、macOS、Windows 三端桌面平台  
**Project Type**: 后台本地 HTTP/JSON 微服务（静态核心库 `translator_core` + 可执行服务端 `translator_server` + 单元测试 `translator_tests`）  
**Performance Goals**: 单次本地词典查询与上下文取词响应 < 50ms；大词典按需解压单条 record block，不整库驻留解压正文  
**Constraints**: 仅监听 `127.0.0.1`；不解析 `.mdd` 媒体包；不打包受版权保护的 `.mdx` 词典；不实现具体 LLM/NMT 整句模型调用  
**Scale/Scope**: 新增 `services/translator/` 目录及根 `CMakeLists.txt` 单行接入，不触碰 `linux/proxima` 与 `tools/pdf`

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

### 原则 I–VI 逐条核对（Pre-Design & Post-Design）

| 宪章条款 | 核对结果 | 说明 |
| :--- | :---: | :--- |
| **I. 显式需求是唯一授权范围** | ✅ 通过 | 严格限定在 Feature 1（`services/translator` 后台服务），未提前实现 Feature 2（取词窗口）或 Feature 3（内容区悬停接入），未接入 `magnetic` 模型 |
| **II. 未决策不得默认，Assumption 不得充当决策** | ✅ 通过 | 服务命名、词典格式（`.mdx` HTML 基础清洗 + SQLite）、统一本地 HTTP/1.1 + JSON 及 3-Feature 拆分均由用户明确选定 |
| **III. 推荐不是批准** | ✅ 通过 | 全部采纳用户显式选择的选项 1 |
| **IV. 内部细节低摩擦，外部行为高控制** | ✅ 通过 | 以下纯内部细节由 Agent 自主决定并单行记录：默认端口 `18900`、复用 `workflow` `WFHttpServer`、内置轻量 RIPEMD-128 解密、最大 `@LINK=` 深度 `8` 及最大中文匹配长度 `12` 码点 |
| **V. 最小必要修改与实施边界** | ✅ 通过 | 仅新增 `services/translator/` 并在根 `CMakeLists.txt` 添加 `add_subdirectory(services/translator)`，不修改既有服务与 UI |
| **VI. 预授权质量基线不得发明产品语义** | ✅ 通过 | 为 HTTP JSON 解析、`cursorOffset` 校验、损坏词典与单元测试提供完整质量保障，不改变其他模块行为 |

### 判定程序 (a)–(e) 核查

- **(a) 外部可观察行为**：HTTP 端点路径、JSON 字段、`.mdx` 清洗、上下文最大匹配及 `provider_unavailable` 响应均已明确，无未决项。
- **(b) 公共契约/数据模型/权限**：已固化于 [translator-http-contract.md](./contracts/translator-http-contract.md) 与 [data-model.md](./data-model.md)。
- **(c) 安全/隐私/认证**：仅绑定 `127.0.0.1` 本地回环，不对外暴露公网端口。
- **(d) 依赖/部署/运维**：零新增 `vcpkg.json` 依赖，全部复用仓库现有依赖包。
- **(e) 成本/性能量级**：按需块解压与 SQLite 只读索引，内存可控且毫秒级响应。

**结论**：Pre-Design 与 Post-Design 门禁均 **PASSED**，无 `[NEEDS CLARIFICATION]` 残留。

## Project Structure

### Documentation (this feature)

```text
specs/024-translation-service/
├── plan.md                              # 本文件（/speckit-plan 产物）
├── research.md                          # Phase 0 技术调研与决策
├── data-model.md                        # Phase 1 数据模型
├── quickstart.md                        # Phase 1 构建与 curl 验证指南
├── contracts/
│   └── translator-http-contract.md      # Phase 1 HTTP/1.1 + JSON 契约
├── checklists/
│   └── requirements.md                  # 规范质量检查清单
└── spec.md                              # 功能规范
```

### Source Code (repository root)

```text
CMakeLists.txt                                      # 添加 add_subdirectory(services/translator)

services/translator/
├── CMakeLists.txt                                  # 定义 translator_core、translator_server 与 translator_tests
├── core/
│   ├── types.h                                     # DictionaryInfo、LookupEntry、Request/Response 结构体
│   ├── html_sanitizer.h / html_sanitizer.cpp       # MDict HTML 标签清洗与常见实体解码
│   ├── word_extractor.h / word_extractor.cpp       # UTF-8 码点切词与中文最大匹配算法
│   └── translation_provider.h                      # ITranslationProvider 接口与 NullTranslationProvider
├── dict/
│   ├── dictionary_backend.h                        # IDictionaryBackend 纯虚接口
│   ├── dictionary_manager.h / dictionary_manager.cpp # 多词典加载、扩展名分派、聚合查询与容错
│   ├── sqlite/
│   │   └── sqlite_dictionary.h / .cpp              # SQLite (ECDICT 兼容) 只读词典后端
│   └── mdx/
│       ├── ripemd128.h / ripemd128.cpp             # 轻量标准 RIPEMD-128 摘要（v2.0 索引解密）
│       └── mdx_dictionary.h / mdx_dictionary.cpp   # MDict v1.2/v2.0 解析、按需解压与 @LINK= 防循环
├── server/
│   ├── http_server.h / http_server.cpp             # 基于 WFHttpServer 的 127.0.0.1 HTTP/1.1 + JSON 路由
│   └── main.cpp                                    # 命令行参数解析（--port / --dict / --dict-dir）与服务入口
└── tests/
    └── translator_tests.cpp                        # CTest 单元测试（SQLite/MDX/WordExtractor/HTTP 端到端）
```

**Structure Decision**: 参照 [services/vulcan/CMakeLists.txt](file:///Users/Larry/Projects/PROXIMA/proxima/services/vulcan/CMakeLists.txt) 将核心逻辑收敛至 `translator_core` 静态库，由 `translator_server` 可执行程序与 `translator_tests` 单元测试共同链接，确保可测试性与模块解耦。

## Complexity Tracking

无宪章违规项，无需额外复杂度豁免说明。
