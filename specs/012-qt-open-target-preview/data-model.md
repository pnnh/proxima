# Data Model: 打开目标与本地预览

**特性**: 012-qt-open-target-preview  
**日期**: 2026-11-09

## 实体

### NavigationSession（扩展）

| 字段 | 说明 |
|------|------|
| currentPath / currentUri | 当前规范地址（目录或文件本地路径，或网页 URL） |
| contentKind | `file` \| `web`（011 兼容） |
| localMode | 仅当 `contentKind=file`：`directory` \| `textPreview` \| `imagePreview` \| `fileInfo` |
| history | 有序 `HistoryEntry[]` + 当前索引 |
| lastError | 用户可见错误 |

### HistoryEntry

| 字段 | 说明 |
|------|------|
| kind | `file` \| `web` |
| uri | 本地绝对路径或 http(s) URL |

恢复 `file` 项时：**重探测**文件系统类型 → 设置 `localMode`（见 research §2）。

### LocalTargetClassification（派生，不持久化）

输入：本地绝对路径  
输出：`localMode` + 校验错误（可选）

规则顺序见 [research.md](./research.md) §3。

### PreviewPayload（UI 瞬时）

| 模式 | 数据 |
|------|------|
| textPreview | 文本字符串（可能截断标志） |
| imagePreview | `file://` 图像源 URL |
| fileInfo | name, sizeBytes, modifiedAt |
| directory | 既有 FileViewModel 列表 |

## 状态转移（本地）

```text
submit/open → normalize → classify
  directory → 列目录
  textPreview → 读文本（截断）
  imagePreview → 载图
  fileInfo → 元数据
失败 → lastError，保持上一成功状态（与 009 一致）
```

## 持久化

本切片**无**新表。停止经 UI 向 `locations` 插入。
