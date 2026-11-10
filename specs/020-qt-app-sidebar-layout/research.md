# Research: 020 应用级主侧边栏布局

## Decision: 展开钮提升为 FilesPage 根级固定层

**Rationale**: 规格要求按钮屏幕坐标在展开前后不变，且展开后落在侧栏左上。若留在「被右移的 tabBar」内会随 chrome 右移，违反 FR-003/004。

**Alternatives considered**: 侧栏内再放一颗按钮（位置会变或重复）——拒绝。

## Decision: 主 chrome 统一 `anchors.left` 贴侧栏右缘

**Rationale**: 标签栏、地址栏、命令条、错误条、Loader 共用同一左缘，才能呈现「整体被推开」。

**Alternatives considered**: 仅 Loader 右移（现状）——拒绝，正是本期要改的语义。

## Decision: 侧栏顶预留标签栏等高条带

**Rationale**: 展开钮叠在侧栏左上；搜索框若顶对齐会与按钮重叠。

**Alternatives considered**: 缩小按钮或移入列表——拒绝，违背固定位置要求。

## Decision: BookmarkViewModel 保持侧栏子树内常驻

**Rationale**: 现状收起时 `visible/width` 变化但对象不销毁，星标联动已依赖此模型；不迁移以免扩大 diff。
