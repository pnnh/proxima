# Contract: 本地目标打开与预览

**特性**: 012-qt-open-target-preview  
**日期**: 2026-11-09  
**实现锚点**: `NavigationSession`、`FilesPage.qml`（及预览子组件）

## 1. 地址栏「打开」

| 项 | 约定 |
|----|------|
| 入口 | 地址栏最左侧打开控件 |
| 选择器 | 单选；目标为文件或目录 |
| 确认 | 将选中本地路径规范后交给与地址栏确认相同的提交 API（`submitAddress` 或严格等价包装） |
| 取消 | 无状态变更 |
| 禁止 | 将选择结果写入 `locations` / 收藏 |

## 2. `submitAddress` 本地分支（扩展）

对规范化后的本地路径：

1. 若不存在或不可访问 → 失败，`lastError` 可读，不推进历史。
2. 若为目录 → `contentKind=file`，`localMode=directory`，刷新列表；记历史。
3. 若为文件 → 按扩展名分类：
   - 图片白名单 → `imagePreview`
   - 文本白名单 → `textPreview`
   - 其它 → `fileInfo`
4. 文件模式同样记入统一历史（`kind=file`，uri=绝对路径）。

`http`/`https` 行为保持 011 契约。

## 3. 规范化

| 输入 | 输出 |
|------|------|
| `file://` 本地 URL | `QUrl::toLocalFile` 得绝对路径 |
| `~/…` | 展开主目录 |
| Windows `X:\…` / `X:/…` | `QUrl::fromLocalFile` → 本地路径 |
| 已是绝对 Unix 路径 | 规范化分隔符后使用 |

`quark::ResolvePath` 若被调用：剥离 `file://` 后必须对剥离结果继续解析并返回本地路径（不得在已剥离时仍返回原始带 scheme 字符串）。

## 4. 预览 UI

| localMode | 要求 |
|-----------|------|
| directory | 既有列表 |
| textPreview | 只读文本；≥512KiB 截断并提示 |
| imagePreview | 居中 + PreserveAspectFit |
| fileInfo | 居中：名称、大小、修改时间 |

## 5. 历史

- `goBack` / `goForward` / `reload`：对 `file` 项按 uri 重探测 `localMode` 后显示。
- `reload`：目录重列；文本重读；图片重载源；元数据重读 `QFileInfo`。

## 6. 旧「+」

交付后不得再存在「选择文件夹并 insert locations」的用户入口。
