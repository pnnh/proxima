# Research: Qt 打开目标与本地文件预览

**输入**：[spec.md](./spec.md)、[plan.md](./plan.md)  
**日期**: 2026-11-09

## 1. 打开控件与选择器

**Decision**: 在地址栏行最左侧放置打开按钮；使用 Qt Quick Dialogs 的文件对话框，配置为**可同时选文件或目录、单选**（若平台对话框无法「文件或目录」合一，则采用「可选文件；若用户需目录则另提供目录模式」的最小可行方案——优先尝试 `FileDialog`/`FolderDialog` 组合中能单次完成单选的 API；macOS/Linux 上优先 `FileDialog` 的 folder 选项若可用）。确认后将 `selectedFile`/`selectedFolder` 转为本地路径/`file://`，调用活动标签 `submitAddress`（或等价：先写入 draft 再 submit）。

**Rationale**: FR-001–FR-003 要求 GUI 与手输汇合；现有 [`FilesPage.qml`](../../linux/proxima/content/pages/files/FilesPage.qml) 已有 `FolderDialog` 绑定「+」写 locations，可迁址改义。

**Alternatives considered**: 仅 FolderDialog — 无法选文件，违反 FR-002。拒绝。

## 2. 本地内容模式与历史项

**Decision**: 在保持 `contentKind` 顶层为 `file` | `web`（011 兼容）的前提下，增加 `localMode`（或等价）：`directory` | `textPreview` | `imagePreview` | `fileInfo`。历史项在 `kind=file` 时 `uri` 可为目录或文件路径；恢复时重新探测类型并设置 `localMode`（避免历史里存过期类型导致文件被替换后行为诡异——也可存 mode 快照，恢复时若类型变化则重探测；**采用：入历史时记录 uri，恢复时重探测**）。

**Rationale**: 网页路径不变；本地扩展预览无需把 web 历史模型拆开。

**Alternatives considered**: 把 `contentKind` 拆成五态 — 会波及 011 WebPane 切换条件，改动面更大。

## 3. 类型判定

**Decision**:

| 判定顺序 | 规则 |
|----------|------|
| 1 | 路径存在且为目录 → `directory` |
| 2 | 扩展名（小写）∈ 图片白名单 `{png,jpg,jpeg,gif,webp,bmp}` → `imagePreview` |
| 3 | 扩展名 ∈ 文本白名单（plan 固定，至少含 `txt,md,json,xml,csv,log,cmake,toml,yml,yaml,ini,html,htm,css,js,ts,py,cpp,h,hpp,c,cc,rs,go,java,sh,bat,ps1,qml`）→ `textPreview` |
| 4 | 否则 → `fileInfo` |

不在本切片做 MIME 嗅探主路径；扩展名优先，简单可测。

**Rationale**: 与 spec Assumptions 一致；避免二进制误当文本。

**Alternatives considered**: 按文件头探测编码 — 可 Follow-up，不阻塞。

## 4. 文本截断

**Decision**: 只读加载时最多读取前 **512 KiB**；若文件更大，UI 提示「已截断」。编码：优先 UTF-8，失败则按本地 8-bit/Latin1 只读展示（不写回）。

**Rationale**: Edge case「超大文本」；512 KiB 为内部性能细节，不改变「只读可感知」外部语义。

## 5. 图片预览

**Decision**: QML `Image` + `PreserveAspectFit`，居中；源为 `file://` URL。加载失败 → 降级 `fileInfo` 或简短错误（不崩溃）。

**Rationale**: FR-007；Qt 内置解码覆盖白名单格式。

## 6. 元数据面板

**Decision**: 展示 `QFileInfo`：fileName、size（可读字节）、lastModified。居中布局。

**Rationale**: FR-009。

## 7. 路径规范化与 ResolvePath

**Decision**:

1. 对外契约继续以 **Qt `QUrl::fromLocalFile` / `toLocalFile` / `isLocalFile`** 为跨平台权威（延续 009 research）。
2. Windows 盘符：若输入匹配盘符路径形态，先 `QUrl::fromLocalFile` 再导航。
3. **修复** `quark::ResolvePath`：剥离 `file://` 后应对 `newPath` 继续处理并在非 `~/`/`./` 时返回规范化后的本地路径（而非原始 `path`）；补充单测；评估 pulsar/syncer 调用方（行为应变「更正确」，回归冒烟）。
4. `NavigationSession::normalizeLocalPath` / 文件存在性校验：目录用现有 `isAccessibleDirectory`；**文件**改为「存在且为常规文件、可读」类校验，再设 mode。

**Rationale**: 伞形 §7.5 与 FR-011；009 已记录 ResolvePath bug，本切片授权修复。

**Alternatives considered**: 仅 Qt 层绕过永不改 quark — 可工作但留下公共底座陷阱；用户倾向可改造。

## 8. 移除旧「+」

**Decision**: 删除 FilesPage 中将 FolderDialog 结果 `add` 到 LocationViewModel 的「+」按钮及处理；FolderDialog/FileDialog 仅服务地址栏打开。侧栏列表本切片可仍绑定旧 locations 数据（只读残留），但不新增。

**Rationale**: FR-012；清空/迁移留给 013。

## 9. 内容区切换

**Decision**: FilesPage 在 `contentKind===web` 时仍 WebPane；`file` 时按 `localMode` 切换 Directory 列表 / Text / Image / FileInfo。双击目录进入子目录逻辑保留；双击文件 → `submitAddress(filePath)` 进入预览（与打开图标一致）。

**Rationale**: 统一管道；列表内打开文件是自然延伸且不新增产品入口类型。
