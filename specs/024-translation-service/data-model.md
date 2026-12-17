# 数据模型（Phase 1）：本地翻译与词典服务（services/translator）

**Feature**: `024-translation-service` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

---

## 1. `ServerConfig`（服务启动配置）

| 字段 | 类型 | 说明 | 约束 / 校验规则 |
| :--- | :--- | :--- | :--- |
| `host` | `std::string` | 监听地址 | 固定为 `"127.0.0.1"`（仅本机回环） |
| `port` | `uint16_t` | 监听端口 | 默认 `18900`；支持 `0`（由操作系统分配可用端口） |
| `dictPaths` | `std::vector<std::string>` | 显式传入的词典文件路径列表 | 通过 `--dict <path>` 多次指定 |
| `dictDirs` | `std::vector<std::string>` | 词典扫描目录列表 | 通过 `--dict-dir <dir>` 指定，扫描 `.mdx`/`.db`/`.sqlite`/`.sqlite3` |

---

## 2. `DictionaryInfo`（词典状态实体）

| 字段 | 类型 | 说明 | 约束 / 校验规则 |
| :--- | :--- | :--- | :--- |
| `id` | `std::string` | 词典唯一标识 | 基于加载序号/路径生成 |
| `name` | `std::string` | 词典名称 | 来自 `.mdx` `Title` 或文件名（不含扩展名） |
| `format` | `std::string` | 词典格式 | `"mdx"` \| `"sqlite"` |
| `path` | `std::string` | 词典文件绝对路径 | 必填 |
| `status` | `std::string` | 加载状态 | `"loaded"` \| `"error"` |
| `error` | `std::string` | 失败原因 | 仅 `status == "error"` 时非空 |

---

## 3. `LookupEntry`、`LookupRequest` 与 `LookupResponse`（查词模型）

### `LookupEntry`
| 字段 | 类型 | 说明 |
| :--- | :--- | :--- |
| `headword` | `std::string` | 命中的词头 |
| `phonetic` | `std::string` | 音标（若有，否则为空字符串） |
| `definition` | `std::string` | 清洗后的可读释义文本 |
| `dictionary` | `std::string` | 来源词典名称 |

### `LookupRequest`
| 字段 | 类型 | 说明 | 校验规则 |
| :--- | :--- | :--- | :--- |
| `word` | `std::string` | 直接查词词条 | 与 `text` 二选一；非空 |
| `text` | `std::string` | 悬停上下文文本片段 | 与 `word` 二选一；非空 |
| `cursorOffset` | `int` | 光标在 `text` 中的 Unicode 码点索引 | 传 `text` 时必填；须满足 `0 <= cursorOffset < codepointCount(text)` |

### `LookupResponse`
| 字段 | 类型 | 说明 |
| :--- | :--- | :--- |
| `found` | `bool` | 是否至少命中一条释义 |
| `matchedWord` | `std::string` | 实际提取/最大匹配命中的词汇 |
| `entries` | `std::vector<LookupEntry>` | 按词典顺序聚合的释义列表 |

---

## 4. `TranslateRequest` 与 `TranslateResponse`（整句翻译预留模型）

| 字段 | 类型 | 说明 | 校验规则 |
| :--- | :--- | :--- | :--- |
| `text` | `std::string` | 待翻译原文或段落 | 必填，非空白 |
| `from` | `std::string` | 源语言（可选） | `"auto"`（默认）\| `"zh"` \| `"en"` |
| `to` | `std::string` | 目标语言（可选） | `"auto"`（默认）\| `"zh"` \| `"en"` |
| `status` | `std::string` | 响应状态 | `"ok"` \| `"provider_unavailable"` |
| `provider` | `std::string` | 实际执行的 Provider 名称 | 首版无模型时为 `"none"` |
| `translatedText` | `std::string` | 译文结果 | `provider_unavailable` 时为空字符串 |
| `message` | `std::string` | 说明文案 | `provider_unavailable` 时提示尚未接入整句翻译后端 |
