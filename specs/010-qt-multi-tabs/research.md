# Research: Qt 文件壳多标签会话

**日期**: 2026-11-09

## 1. 每标签会话实例

**Decision**: 每个标签对应一个独立的 `NavigationSession` 实例（QML 动态创建或 C++ 工厂），禁止多标签共享同一会话对象。

**Rationale**: FR-002；009 会话已封装路径与历史，复用成本最低。

**Alternatives considered**: 单一会话 + 序列化/恢复快照 — 复杂且易串台，拒绝。

## 2. 内容区是否每标签缓存视图

**Decision**: MVP 使用「活动标签切换时把 `FilesDetail.navigationSession`（及列表 parentPath）切到活动会话」；可用单 `Loader`/`FilesDetail` 实例换绑会话，不必为每标签保留完整 ListView 实例。

**Rationale**: 原则 V 最小改动；切换时按活动 `currentPath` 重载列表即可满足 SC-001。

**Alternatives considered**: 每标签一个 `FilesDetail` 堆叠隐藏 — 内存更高，非 MVP 必需。

## 3. 标签栏 UI 承载

**Decision**: 在 `FilesPage` 顶部（工具栏之上或与工具栏组合）增加标签行：标签按钮 + 「+」新建；关闭按钮在标签上（最后一标签禁用关闭）。

**Rationale**: 对标伞形 Win11 资源管理器 chrome；改动集中 FilesPage。

**Alternatives considered**: 独立 Window 每标签 — 超出范围。

## 4. 标题派生

**Decision**: 标题取 `currentPath` 的末段目录名（`QFileInfo::fileName` 或 QML 等价）；根路径 `/` 时显示 `/` 或固定文案「根目录」。

**Rationale**: FR-011；实现简单、可测。

**Alternatives considered**: 完整路径作标题 — 过长，拒绝为本切片默认。

## 5. 与侧栏交互

**Decision**: `pathChanged` / `resetTo` 仅打到活动标签会话（现有 FilesPage 信号链改为取 `activeSession`）。

**Rationale**: FR-009。

**Alternatives considered**: 侧栏打开总是新建标签 — 未授权，拒绝。
