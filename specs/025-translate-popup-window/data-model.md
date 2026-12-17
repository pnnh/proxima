# Phase 1 数据模型：`MTTranslate` 独立取词翻译窗口

**Feature**: `025-translate-popup-window` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

本文档定义 `MTTranslateCore` 与 QML 视图层之间共享的核心实体、字段约束及状态转换规则。

---

## 1. `WindowMode`（窗口定位模式）

| 枚举值 | 协议字符串 | 说明 |
|---|---|---|
| `Pinned` | `"pinned"` | 自由置顶模式，始终置于普通窗口之上，支持按住标题栏拖动及边缘缩放 |
| `FollowMouse` | `"follow_mouse"` | 跟随鼠标模式，依据外部坐标 `(cursorX, cursorY)` 自动定位并防越界裁剪 |
| `DockLeft` | `"dock_left"` | 左侧吸附模式，紧贴 `anchorRect` 左外侧且等高 |
| `DockRight` | `"dock_right"` | 右侧吸附模式，紧贴 `anchorRect` 右外侧且等高 |

**校验规则**：
- 仅允许上述四种取值；控制接口收到未知模式字符串时返回 `400 Bad Request`。
- 用户手动拖动标题栏时，若当前为 `FollowMouse` / `DockLeft` / `DockRight`，自动切换为 `Pinned` 以尊重用户手动位置。

---

## 2. `AnchorGeometry`（主窗口锚点几何）

| 字段 | 类型 | 校验规则 |
|---|---|---|
| `x` | `int` | 全局屏幕坐标系 X（像素） |
| `y` | `int` | 全局屏幕坐标系 Y（像素） |
| `width` | `int` | 必须 `> 0` 才视为有效锚点 |
| `height` | `int` | 必须 `> 0` 才视为有效锚点 |
| `valid` | `bool` | 当且仅当 `width > 0 && height > 0` 时为 `true` |

---

## 3. `PlacementInput` / `PlacementResult`（窗口几何计算输入与输出）

### `PlacementInput`
- `mode`: `WindowMode`
- `currentRect`: `QRect`（默认宽高 `320×440`，最小宽高 `260×320`）
- `cursorPos`: `QPoint`（最近一次外部传入的光标全局坐标）
- `hasCursor`: `bool`
- `anchorRect`: `AnchorGeometry`
- `availableGeometry`: `QRect`（目标点/锚点所在屏幕的 `QScreen::availableGeometry()`）
- `globalPositioningSupported`: `bool`（Linux Wayland 下为 `false`）

### `PlacementResult`
- `shouldMove`: `bool`（`globalPositioningSupported == false` 或 `Pinned` 时为 `false`）
- `targetRect`: `QRect`（计算并裁剪后的目标窗口矩形；`DockLeft`/`DockRight` 下 `height == clamp(anchorRect.height, minHeight, availableGeometry.height())`）

---

## 4. `LookupEntryView`（单条词典释义视图）

| 字段 | 类型 | 说明 |
|---|---|---|
| `headword` | `QString` | 词典匹配到的词头 |
| `phonetic` | `QString` | 音标（可为空字符串） |
| `definition` | `QString` | 经 `services/translator` 清洗后的纯文本释义 |
| `dictionary` | `QString` | 来源词典名称 |

---

## 5. `LookupDisplayState`（查词展示状态）

| 字段 | 类型 | 说明 |
|---|---|---|
| `status` | `LookupStatus` | `Idle` \| `Loading` \| `Found` \| `NotFound` \| `ServiceUnavailable` \| `Error` |
| `requestId` | `quint64` | 单调递增请求序号，用于丢弃乱序旧响应 |
| `queryText` | `QString` | 用户输入或外部传入的原始待查词/文本片段 |
| `matchedWord` | `QString` | 服务端实际提取并命中的词条（如中文最大匹配结果） |
| `entries` | `QList<LookupEntryView>` | 释义列表（仅 `Found` 状态非空） |
| `errorMessage` | `QString` | `ServiceUnavailable` / `Error` 时的可读提示 |

### 状态转换规则

```text
  [Idle]
    │
    ├── 发起有效查词 (requestId = ++seq) ──▶ [Loading]
    │                                         │
    │   ┌── 收到新查词请求 (abort 旧请求) ────────┘ (重新进入 Loading, seq++)
    │   │
    │   ├── 响应 requestId != seq ──▶ (忽略并丢弃)
    │   │
    │   ├── 响应 found == true  ──▶ [Found] (展示 matchedWord + entries)
    │   ├── 响应 found == false ──▶ [NotFound] (展示未命中提示)
    │   ├── 网络不可达 / 超时   ──▶ [ServiceUnavailable] (展示服务未连接提示)
    │   └── HTTP 400 / JSON 异常 ─▶ [Error] (展示参数或响应错误)
```

---

## 6. `ControlCommand`（外部控制指令模型）

- `LookupCommand`: `word`（可选） / `text` + `cursorOffset`（可选），`cursorX` / `cursorY`（可选），`anchorRect`（可选），`show`（默认 `true`）。校验：`word` 与 `text` 不可同时为空白；若提供 `text` 且提供 `cursorOffset`，须满足 `0 <= cursorOffset <= text.length()`。
- `AnchorCommand`: `x`, `y`, `width` (`> 0`), `height` (`> 0`)。
- `ModeCommand`: `mode` (`"pinned" | "follow_mouse" | "dock_left" | "dock_right"`)。
- `ShowCommand`: `cursorX` / `cursorY`（可选），`anchorRect`（可选），`activate`（默认 `false`）。
- `HideCommand`: 无必填字段，立即隐藏窗口。
