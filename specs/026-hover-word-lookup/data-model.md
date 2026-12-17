# Phase 1 数据模型：`MTProxima` 与 `MTPdf` 内容区悬停取词集成

**Feature**: `026-hover-word-lookup` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

本文档定义共享悬停取词协调模块 `MTHoverLookup`（`common/hover_lookup`）的核心数据结构与状态流转。

---

## 1. `ContentSourceType`（内容源类型）

| 字符串标识 | 说明 |
|---|---|
| `"text"` | `MTProxima` 文本预览区（`TextPreviewPane.qml`） |
| `"file_list"` | `MTProxima` 文件列表名称列（`FilesDetail.qml`） |
| `"pdf"` | `MTPdf` / `MTProxima` 内嵌 PDF 文本层（`PdfViewer.qml`） |
| `"web"` | `MTProxima` 网页浏览区（`WebPane.qml`） |

---

## 2. `PendingHover`（待发送悬停上下文）

| 字段 | 类型 | 校验规则 |
|---|---|---|
| `clippedText` | `QString` | 经 `clipContext` 截取后的局部上下文，不可仅为空白 |
| `cursorOffset` | `int` | 相对于 `clippedText` 的字符偏移，`0 <= cursorOffset <= clippedText.length()` |
| `globalX` | `int` | 鼠标全局屏幕坐标 X |
| `globalY` | `int` | 鼠标全局屏幕坐标 Y |
| `sourceType` | `QString` | 来自 `ContentSourceType` |
| `queryKey` | `QString` | `sourceType + "|" + clippedText + "|" + QString::number(cursorOffset)`，用于同词微动去重 |

**过滤规则**：
- 若原始文本空白或 `clippedText` 仅包含空白与标点符号，或 `clippedText[cursorOffset]` 邻近全为空白/标点且无有效字符，丢弃该悬停上下文并中止防抖定时器。

---

## 3. `AnchorRect`（主窗口几何矩形）

| 字段 | 类型 | 校验规则 |
|---|---|---|
| `x` | `int` | 全局屏幕坐标系 X |
| `y` | `int` | 全局屏幕坐标系 Y |
| `width` | `int` | 必须 `> 0` |
| `height` | `int` | 必须 `> 0` |

---

## 4. `HoverLookupState`（悬停取词会话状态）

| 字段 | 类型 | 说明 |
|---|---|---|
| `enabled` | `bool` | 取词开关，默认 `false` |
| `debounceMs` | `int` | 悬停防抖间隔，默认 `250` |
| `anchorThrottleMs` | `int` | 主窗口几何同步节流间隔，默认 `50` |
| `lastQueryKey` | `QString` | 最近一次已推送查词的去重键 |
| `lastAnchorRect` | `QRect` | 最近一次已发送至 `MTTranslate` 的有效锚点矩形 |
| `pendingAnchor` | `QRect` | 节流周期内待发送的最新主窗口矩形 |
| `hasPendingAnchor` | `bool` | 是否存在待发送锚点 |

### 状态转换规则

```text
  [Disabled (enabled == false)]
     │
     ├── setEnabled(true) ──▶ 异步探测 GET /health（失败则拉起 MTTranslate）──▶ [Enabled: Idle]
     │
  [Enabled: Idle]
     ├── reportHover(...) ──▶ (无效文本 -> cancelHover)
     │                    └─▶ (有效文本 -> 写入 pendingHover, 重启 250ms 防抖定时器) ──▶ [Enabled: Debouncing]
     │
  [Enabled: Debouncing]
     ├── reportHover(...) ──▶ 更新 pendingHover, 重置 250ms 定时器
     ├── cancelHover()    ──▶ 停止定时器, 回到 [Enabled: Idle]
     ├── 定时器到期       ──▶ (queryKey == lastQueryKey -> 跳过)
     │                    └─▶ (新 queryKey -> 记录 lastQueryKey, POST /v1/lookup) ──▶ [Enabled: Idle]
     │
  [Any Enabled State]
     └── setEnabled(false) ──▶ 停止所有定时器, 清空 lastQueryKey, 发送 POST /v1/hide ──▶ [Disabled]
```
