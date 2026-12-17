# 桥接接口契约：`MTHoverLookup` ↔ QML / `MTTranslate`

**Feature**: `026-hover-word-lookup` | **Date**: 2026-12-17 | **Spec**: [spec.md](../spec.md)

本文档定义 `HoverLookupClient` 向 `MTProxima` / `MTPdf` QML 层暴露的桥接接口，以及与 `MTTranslate`（025）本地控制端（[mttranslate-control-contract.md](../../025-translate-popup-window/contracts/mttranslate-control-contract.md)）之间的 HTTP 调用映射。

---

## 1. QML 暴露属性与方法（`hoverLookupClient`）

### 属性（`Q_PROPERTY`）
- `enabled` (`bool`, READ/WRITE, NOTIFY `enabledChanged`): 悬停取词开关状态，默认 `false`。
- `controlUrl` (`QUrl`): `MTTranslate` 控制端地址，默认 `http://127.0.0.1:18901`。

### 方法（`Q_INVOKABLE`）
1. `void reportHover(const QString &text, int cursorOffset, int globalX, int globalY, const QString &sourceType)`
   - 上报一次内容区悬停捕获。若 `enabled == false` 立即忽略；否则截取上下文并启动/重置防抖定时器。
2. `void cancelHover()`
   - 当鼠标离开内容区、落入空白处或窗口失焦时取消待触发的防抖请求。
3. `void updateAnchor(int x, int y, int width, int height)`
   - 仅当 `enabled == true` 且 `width > 0 && height > 0` 时，按节流周期（默认 `50ms`）向 `MTTranslate` 同步主窗口几何。

---

## 2. 对 `MTTranslate` 本地控制端的 HTTP 调用映射

所有请求均为异步非阻塞、`1000ms` 超时（`/health` 探测 `600ms`），失败时静默忽略并记录 debug 日志：

| 触发时机 | 目标端点 | 请求载荷示例 |
|---|---|---|
| `setEnabled(true)` | `GET /health` | 无；若超时或失败则尝试 `QProcess::startDetached` 拉起 `MTTranslate` |
| 防抖定时器到期且通过去重 | `POST /v1/lookup` | `{"text":"...","cursorOffset":12,"cursorX":640,"cursorY":420,"show":true}` |
| 主窗口移动/缩放且 `enabled == true` | `POST /v1/anchor` | `{"x":100,"y":80,"width":1280,"height":800}` |
| `setEnabled(false)` | `POST /v1/hide` | `{}` |
