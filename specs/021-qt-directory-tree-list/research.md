# Research: 021

## Decision: 扁平可见行 + 树节点懒加载（保留 FileViewModel 名）

**Rationale**: 现有 QML 已绑定 `FileViewModel`；扁平行便于 ListView + 分栏；展开时 `beginInsertRows` 插入子行。

**Alternatives**: Qt `TreeView`/`QAbstractItemModel` 树 — 与现有 ListView/命令条选中改动面更大，拒本期。

## Decision: 大小/类型用 QFileInfo 在 Qt 层补齐

**Rationale**: quark `MTFileModel` 无 size；UpdateTime 已有。避免改 quark API。

## Decision: 外层横向 Flickable + 内层纵向 ListView

**Rationale**: 列总宽可超视口；表头与行同宽同步；表头钉在 ListView 上方（Column 布局）。
