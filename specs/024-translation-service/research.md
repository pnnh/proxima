# 技术调研与决策（Phase 0）：本地翻译与词典服务（services/translator）

**Feature**: `024-translation-service` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

本调研文档汇总 `services/translator`（HTTP/1.1 + JSON 服务端、MDict `.mdx` 与 SQLite 词典引擎、上下文取词与整句翻译 Provider 抽象）所需的技术决策、依据与备选方案。所有外部可观察行为均已锁定，无未决 `[NEEDS CLARIFICATION]` 项。

---

## 1. 本地 HTTP/1.1 服务端选型

- **Decision**: 复用仓库 `vcpkg.json` 中已安装的 `workflow`（0.11.8，`WFHttpServer`）实现纯 C++23 HTTP/1.1 + JSON 服务端，仅绑定 `AF_INET` `127.0.0.1` 回环地址（支持 `--port <N>` 及 `--port 0` 动态分配并输出实际监听端口）。JSON 序列化复用 `nlohmann_json`，日志复用 `spdlog`。
- **Rationale**:
  - `services/magnetic` 与 `services/vulcan` 均保持纯 C++ 服务架构（不依赖 Qt），继续复用已安装的 `workflow` / `nlohmann_json` / `spdlog` 无需新增任何 `vcpkg.json` 依赖，且天然支持 Linux / macOS / Windows 三端。
  - 统一本地 HTTP/1.1 + JSON 让后续 `MTProxima`、`MTPdf`、独立取词窗口以及 `curl` 开发调试共用同一套协议。
- **Alternatives considered**:
  - **引入 `cpp-httplib` 或 `Boost.Beast`**：前者需新增依赖，后者路由与请求体解析样板代码较多；`workflow` 已在 `vcpkg` 中就绪且性能高。

---

## 2. 词典后端抽象与多词典聚合

- **Decision**: 定义纯虚接口 `IDictionaryBackend`（提供 `info()`、`load()`、`lookupExact(word)`、`hasWord(word)`），并由 `DictionaryManager` 统一管理多本词典：
  - 按文件扩展名自动分派后端：`.mdx` → `MdxDictionary`，`.db` / `.sqlite` / `.sqlite3` → `SqliteDictionary`。
  - 支持 `--dict <path>`（可多次传入）与 `--dict-dir <dir>` 扫描加载；单本损坏或格式不受支持时记录 `status = "error"` 与 `error` 描述并安全跳过，不阻塞其他词典及服务启动。
  - 查词时按挂载顺序聚合所有词典命中的 `LookupEntry`。
- **Rationale**:
  - 接口解耦后，`.mdx` 与 SQLite 后端可独立演进与测试，且 `DictionaryManager::hasWord()` 能直接为中文最大匹配算法提供跨词典统一词表探测。

---

## 3. MDict `.mdx` 解析与 HTML 清洗策略

- **Decision**: 在 `services/translator/dict/mdx/` 实现自包含、无额外三方依赖的 MDict v1.2/v2.0 解析器：
  - **头部解析**：读取 UTF-16LE XML 头部，提取 `GeneratedByEngineVersion`、`Encoding`（UTF-8 / UTF-16LE）、`Encrypted` 与 `Title`。
  - **压缩与加密支持**：支持无压缩（`0x00`）与 zlib（`0x02`，复用 `ZLIB::ZLIB`）；遇 LZO（`0x01`）返回明确的“暂不支持 LZO 压缩格式”错误而非崩溃（避免新增 `lzo` 依赖）。支持 `Encrypted=0` 与常见 v2.0 索引加密 `Encrypted=2`（内置标准轻量 RIPEMD-128 与 fast_decrypt 异或解密，不依赖 OpenSSL legacy provider）。
  - **按需读取**：启动时仅解析 keyword index 建立内存词头映射与 record block 偏移/大小表；查词时仅按偏移读取并解压命中的单个 record block，避免大词典整库解压耗尽内存。
  - **重定向与清洗**：支持 `@LINK=` 重定向（最大跳转深度 8 层，防止循环引用死循环）；提供 `HtmlSanitizer` 剥离 `<script>`/`<style>`、将 `<br>`/`<p>`/`<div>`/`<li>` 等块级标签转为换行、去除其余标签并解码常见 HTML 实体，输出干净可读文本（同时保留精简文本）。首版不解析 `.mdd` 媒体包。
- **Rationale**:
  - 市面主流开源 `.mdx` 词典多为 v2.0 zlib 压缩 + `Encrypted=2`；内置轻量 RIPEMD-128 + `zlib` 即可覆盖绝大多数可用 `.mdx` 资源且零外部风险。

---

## 4. SQLite（ECDICT 兼容）词典后端

- **Decision**: 复用 `unofficial::sqlite3::sqlite3`，以 `SQLITE_OPEN_READONLY` 只读打开 SQLite 数据库，兼容标准 ECDICT `stardict` 表（`word`, `phonetic`, `definition`, `translation`, `pos`）：
  - 使用 `WHERE word = ? COLLATE NOCASE` 实现英文大小写不敏感精确查询与 `hasWord` 探测（`SELECT 1 FROM stardict WHERE word = ? COLLATE NOCASE LIMIT 1`）。
  - 同时兼容中文词条作为 `word` 存入的自定义 SQLite 词表，实现中英双向查词与开发期快速测试。
- **Rationale**:
  - ECDICT 是社区最通用的开源英汉 SQLite 格式，零版权障碍且查询性能极高（毫秒级）。

---

## 5. UTF-8 上下文光标取词与整句翻译 Provider 抽象

- **Decision**:
  - **上下文切词（`WordExtractor`）**：将输入 `text` 按 UTF-8 解码为 Unicode 码点数组，严格校验 `0 <= cursorOffset < codepoints.size()`（越界返回 HTTP 400）。
    - 若光标处为 ASCII 字母/数字或紧邻单词内部连接符（`'` / `-`），向左右扩展提取完整英文单词。
    - 若光标处为 CJK 汉字，围绕 `cursorOffset` 枚举覆盖该光标位置的连续中文子串（长度从最大 12 码点递减至 2 码点，优先最长且优先跨度靠前），调用 `DictionaryManager::hasWord` 做最大匹配；若无多字词命中则回退查询光标所在单字。
  - **整句翻译 Provider 抽象（`ITranslationProvider`）**：定义 `name()`、`isAvailable()`、`translate(TranslateRequest)` 接口及默认实现 `NullTranslationProvider`（返回 `status = "provider_unavailable"`），供后续独立 Feature 无缝接入 `services/magnetic`。
- **Rationale**:
  - 按码点索引而非字节索引可保证前端 QML/JS（UTF-16/码点语义）与后端 C++ 在中英文混排时位置严格对齐。
