# Research: 016

**Decision**: 单一 `ContextualCommandBar.qml`，`property string profile`；FilesPage 计算：
- web → `web`
- directory/textPreview/imagePreview/fileInfo → 同名
- else → `none`（visible/height 0）

占位：Row 内 Text 显示配置名。真实按钮 017+ 替换。
