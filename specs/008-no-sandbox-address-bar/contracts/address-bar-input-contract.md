# Contract: 地址栏输入解析

**类型**：应用内 UI 输入契约（非网络/进程间接口）——地址栏文本框提交时的解析规则，是本特性唯一面向用户的"输入接口"，故单独固化为契约，避免实现阶段对边界情况的解读漂移。

**输入**：用户在地址栏编辑态提交（回车）时的原始字符串 `raw`。

**输出**：以下三选一结果：

- `NavigateTo(targetURL)` —— 触发目录跳转（FR-009），随后按 FR-016 展示新虚拟路径。
- `RejectWithContentAreaError(message)` —— 不改变当前浏览目录，内容区域显示 `message`（FR-011/FR-012/FR-014/FR-019）。
- `RejectWithSystemPrompt` —— 不改变当前浏览目录，尝试触发 macOS 系统级授权提示；若无法触发则等价于 `RejectWithContentAreaError`（FR-013）。
- `NoOp` —— 不改变任何状态（`raw` 去除首尾空白后为空，内部细节默认）。

## 解析规则（顺序执行，命中即返回）

1. **空输入**：`raw.trimmingCharacters(in: .whitespaces).isEmpty` → `NoOp`。
2. **首段位置匹配**：将 `raw` 按 `"/"` 切分为 `segments`。若 `segments[0]` 与某个已收藏"位置" `displayName` 精确相等（`==`，区分大小写）→ 进入【虚拟路径分支】，匹配对象取 `savedFolders` 列表（`@Query(sort: \SavedFolder.addedAt)` 顺序）中第一个满足条件的项。
3. **绝对路径分支**：若步骤 2 未命中 → `raw` 必须以 `"/"` 或 `"file:///"` 开头，否则 → `RejectWithContentAreaError("格式错误：需输入已收藏位置下的虚拟路径，或以 / 或 file:/// 开头的绝对路径")`。

### 虚拟路径分支（`segments[0]` 命中已收藏"位置"）

4. 对 `segments[1...]` 中每一段 `s`：
   - 若 `s == "."` 或 `s == ".."` → `RejectWithContentAreaError("路径中不能包含 . 或 ..，请填写完整目录名称")`（FR-019）。
   - 若 `s` 包含 NUL 字符（`\0`）或其他 C0 控制字符 → `RejectWithContentAreaError("路径中包含非法字符")`（FR-012）。
5. 以命中"位置"的 `path` 为根，依次拼接 `segments[1...]` 得到 `targetURL`。
6. 若 `targetURL` 不存在，或存在但不是目录 → `RejectWithContentAreaError("目录不存在或不是有效目录")`（FR-014）。
7. 否则 → `NavigateTo(targetURL)`。

### 绝对路径分支（`raw` 以 `/` 或 `file:///` 开头）

8. 将 `raw` 规范化为文件系统路径（`file:///` 前缀按等效于对应 `/` 路径处理，FR-011 验收场景2）。
9. 若路径包含 NUL 字符或其他 C0 控制字符 → `RejectWithContentAreaError("路径中包含非法字符")`（FR-012）。
10. 若路径不存在，或存在但不是目录 → `RejectWithContentAreaError("目录不存在或不是有效目录")`（FR-014）。
11. 若路径存在且是目录，但应用当前无读权限 → `RejectWithSystemPrompt`（FR-013）。
12. 否则 → `NavigateTo(targetURL)`；跳转后若 `targetURL` 落在某已收藏"位置"根目录范围内，展示层按虚拟路径规则显示（FR-018，属显示层规则，不影响本契约的解析结果类型）。

## 显式排除（不在本契约范围内，由展示层单独处理）

- 编辑态的进入/退出（点击、ESC、外部导航打断）——见 [data-model.md](./data-model.md) 状态流转，非本契约的"提交解析"范畴。
- 虚拟路径的展示格式化（`URL → <位置>/子目录…`）——见 [research.md §6](./research.md#6-虚拟路径解析算法)"展示方向"。

## 用例对照表（验证本契约与 spec 验收场景一致）

| 输入 `raw` | 前置条件 | 结果 | 对应 spec |
|---|---|---|---|
| `"主目录/Documents"` | "主目录"已收藏且存在该子目录 | `NavigateTo` | US3 场景1 |
| `"主目录/不存在的目录"` | "主目录"已收藏，子目录不存在 | `RejectWithContentAreaError` | US3 场景2 |
| `"主目录/../Documents"` | "主目录"已收藏 | `RejectWithContentAreaError`（步骤4命中 `..`） | US3 场景3 |
| `"/Users/示例用户/其他目录"` | 目录存在且可读写 | `NavigateTo` | US4 场景1 |
| `"file:///Users/示例用户/其他目录"` | 同上 | `NavigateTo`（等效于同一绝对路径） | US4 场景2 |
| `"/受保护/目录"` | 目录存在但无权限 | `RejectWithSystemPrompt` | US4 场景3 |
| `"/主目录"`（磁盘根下恰有一个名为"主目录"的真实目录，且存在同名已收藏"位置"） | 输入以 `/` 开头 | 绝对路径分支——按 `"/"` 切分后 `segments[0]` 为空字符串 `""`（因输入以 `/` 开头），不会与任何"位置" `displayName` 相等，天然落入步骤3绝对路径分支，不会误判为虚拟路径 | US4 场景4 |
| `"既不是位置名也不是绝对路径"` | — | `RejectWithContentAreaError`（步骤3） | US4 场景5 |
| `""` / `"   "` | — | `NoOp` | Assumptions（内部细节默认） |
