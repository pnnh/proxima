# HTTP/1.1 + JSON 本地控制契约：`MTTranslate`

**Feature**: `025-translate-popup-window` | **Date**: 2026-12-17 | **Spec**: [spec.md](../spec.md)

`MTTranslate` 本地控制接收端仅监听回环地址 `127.0.0.1:<controlPort>`（默认 `18901`，可通过 `--control-port` 覆盖），供 `MTProxima`、`MTPdf` 或后续特性 3（`026-hover-word-lookup`）推送查词请求、窗口定位锚点及显隐指令。所有请求与响应体均采用 `UTF-8` 编码与 `application/json`。

---

## 1. `GET /health` — 健康检查与状态查询

- **响应 `200 OK`**：
  ```json
  {
    "status": "ok",
    "service": "mt-translate",
    "version": "0.1.0",
    "mode": "pinned",
    "visible": true,
    "globalPositioningSupported": true
  }
  ```

---

## 2. `POST /v1/lookup` — 触发查词并更新定位与显隐

支持直接查词（`word`）或上下文取词（`text` + `cursorOffset`，透传至 `services/translator` `POST /v1/lookup`）。可选携带最新光标位置与主窗口锚点矩形。

- **请求体（示例 A：直接查词 + 跟随鼠标）**：
  ```json
  {
    "word": "explorer",
    "cursorX": 640,
    "cursorY": 420,
    "show": true
  }
  ```
- **请求体（示例 B：上下文取词 + 锚点更新）**：
  ```json
  {
    "text": "跨平台资源管理器项目",
    "cursorOffset": 4,
    "anchorRect": {
      "x": 120,
      "y": 80,
      "width": 1100,
      "height": 720
    },
    "show": true
  }
  ```
- **字段说明**：
  - `word` (`string`, 可选)：直接待查词条，不可仅为空白。
  - `text` (`string`, 可选)：上下文文本，与 `word` 至少提供其一；若提供 `cursorOffset` (`int`) 须在 `[0, utf8OrCharLen]` 合法范围内。
  - `cursorX`, `cursorY` (`int`, 可选)：全局鼠标坐标，需成对提供。
  - `anchorRect` (`object`, 可选)：`MTProxima` 主窗口矩形 `{x, y, width, height}`，其中 `width > 0` 且 `height > 0`。
  - `show` (`bool`, 可选，默认 `true`)：是否在触发查词时显示窗口（不抢占前台焦点）。
- **响应 `202 Accepted`**：
  ```json
  {
    "accepted": true,
    "requestId": 12
  }
  ```
- **错误响应 `400 Bad Request`**：非法 JSON、缺少 `word` 与 `text`、文本为空白或 `anchorRect`/`cursorOffset` 非法。

---

## 3. `POST /v1/anchor` — 同步 `MTProxima` 主窗口几何信息

当 `MTProxima` 主窗口移动或改变尺寸时，同步更新吸附锚点。若当前模式为 `dock_left` 或 `dock_right`，`MTTranslate` 立即重算并贴合等高。

- **请求体**：
  ```json
  {
    "x": 120,
    "y": 80,
    "width": 1100,
    "height": 720
  }
  ```
- **响应 `200 OK`**：
  ```json
  {
    "ok": true
  }
  ```
- **错误响应 `400 Bad Request`**：缺少坐标字段或 `width <= 0` / `height <= 0`。

---

## 4. `POST /v1/mode` — 切换窗口定位模式

- **请求体**：
  ```json
  {
    "mode": "dock_right"
  }
  ```
  `mode` 合法值：`"pinned"` | `"follow_mouse"` | `"dock_left"` | `"dock_right"`。
- **响应 `200 OK`**：
  ```json
  {
    "ok": true,
    "mode": "dock_right"
  }
  ```
- **错误响应 `400 Bad Request`**：`mode` 缺失或不在合法枚举内。

---

## 5. `POST /v1/show` — 显示窗口

- **请求体**（可为空对象 `{}`）：
  ```json
  {
    "cursorX": 640,
    "cursorY": 420,
    "activate": false
  }
  ```
  `activate` 默认为 `false`（不抢占当前前台窗口焦点）；单例二次启动激活时可传 `true`。
- **响应 `200 OK`**：`{"ok":true,"visible":true}`

---

## 6. `POST /v1/hide` — 隐藏窗口

- **请求体**：`{}`（或空请求体）
- **响应 `200 OK`**：`{"ok":true,"visible":false}`

---

## 7. 通用错误约定

- 非法请求体 / 参数错误：`400 Bad Request` → `{"error":"invalid_request","message":"..."}`
- 未知路径：`404 Not Found` → `{"error":"not_found","message":"未知控制接口路径"}`
- 不支持的 HTTP 方法：`405 Method Not Allowed` → `{"error":"method_not_allowed","message":"不支持的请求方法"}`
