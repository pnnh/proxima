# Contract: 目录树列表

1. `toggleExpanded(row)`：仅目录行有效；切换展开并插入/移除可见子行；不改变 `parentPath`/导航。
2. 单击行（非三角）：更新选中 path/name；不导航、不 toggle。
3. 双击目录：`submitAddress(path)`；双击文件：同样 `submitAddress`（预览）。
4. 角色至少：`name` `path` `isDir` `depth` `expanded` `typeText` `modifiedText` `sizeText`。
