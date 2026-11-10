# Data Model: 021

## FileNode（内存）

| 字段 | 说明 |
|------|------|
| path / name / uid | 标识 |
| isDir | 是否目录 |
| sizeBytes | 文件字节；目录为 -1 |
| modified | 修改时间 |
| depth | 缩进层级 |
| expanded | 是否展开 |
| childrenLoaded | 子级是否已加载 |
| children | 子节点 |

## 可见行

模型 `rowCount` = 当前展开后的扁平行序列；角色含 `depth`/`expanded`/`isDir`/`sizeText`/`modifiedText`/`typeText`。
