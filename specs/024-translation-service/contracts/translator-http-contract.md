# HTTP/1.1 + JSON 接口契约（Phase 1）：`services/translator`

**Feature**: `024-translation-service` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

服务仅监听 `127.0.0.1:<port>`，所有请求与响应体均使用 `UTF-8` 编码与 `application/json` 格式。

---

## 1. `GET /health` — 健康检查

- **响应 `200 OK`**：
  ```json
  {
    "status": "ok",
    "service": "translator",
    "version": "0.1.0",
    "dictionariesLoaded": 2
  }
  ```

---

## 2. `GET /v1/dictionaries` — 查询已配置词典状态

- **响应 `200 OK`**：
  ```json
  {
    "dictionaries": [
      {
        "id": "dict-0",
        "name": "ECDICT Sample",
        "format": "sqlite",
        "path": "/path/to/ecdict.sqlite",
        "status": "loaded",
        "error": ""
      },
      {
        "id": "dict-1",
        "name": "Broken",
        "format": "mdx",
        "path": "/path/to/broken.mdx",
        "status": "error",
        "error": "无效的 MDict 文件头"
      }
    ]
  }
  ```

---

## 3. `POST /v1/lookup` — 中英双向查词与上下文光标取词

- **请求体（模式 A：直接查词）**：
  ```json
  {
    "word": "explorer"
  }
  ```
- **请求体（模式 B：上下文光标取词，支持中文最大匹配）**：
  ```json
  {
    "text": "跨平台资源管理器项目",
    "cursorOffset": 4
  }
  ```
- **响应 `200 OK`**（命中）：
  ```json
  {
    "found": true,
    "matchedWord": "资源管理器",
    "entries": [
      {
        "headword": "资源管理器",
        "phonetic": "",
        "definition": "file explorer / resource manager",
        "dictionary": "TestDict"
      }
    ]
  }
  ```
- **响应 `200 OK`**（未命中）：
  ```json
  {
    "found": false,
    "matchedWord": "资源",
    "entries": []
  }
  ```
- **错误响应 `400 Bad Request`**（非法 JSON / 缺少 `word` 与 `text` / 空文本 / `cursorOffset` 越界）：
  ```json
  {
    "error": "invalid_request",
    "message": "cursorOffset 超出文本长度范围"
  }
  ```

---

## 4. `POST /v1/translate` — 整句/段落翻译（预留接口）

- **请求体**：
  ```json
  {
    "text": "Cross-platform file explorer.",
    "from": "en",
    "to": "zh"
  }
  ```
- **响应 `200 OK`**（首版未配置整句翻译 Provider 时）：
  ```json
  {
    "status": "provider_unavailable",
    "provider": "none",
    "translatedText": "",
    "message": "暂未配置整句翻译后端（预留后续接入 magnetic 服务）"
  }
  ```
- **错误响应 `400 Bad Request`**（非法 JSON / 缺少 `text` 或 `text` 为空白）：
  ```json
  {
    "error": "invalid_request",
    "message": "text 不能为空"
  }
  ```

---

## 5. 通用 HTTP 错误约定

- 未知路径：`404 Not Found` → `{"error":"not_found","message":"未知接口路径"}`
- 不支持的方法：`405 Method Not Allowed` → `{"error":"method_not_allowed","message":"不支持的请求方法"}`
