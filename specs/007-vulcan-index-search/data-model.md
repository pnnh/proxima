# Data Model: 位置目录索引与关键词搜索（vulcan 集成）

**Feature**: [spec.md](./spec.md) | **Plan**: [plan.md](./plan.md) | **Research**: [research.md](./research.md)

本特性横跨三层数据形态：vulcan 侧的 sqlite 索引表、vulcan↔Kepler 之间的 gRPC 消息（见 `contracts/vulcan.proto`）、Kepler 侧的内存状态。三者字段对应关系在下文逐一标注。

## 1. sqlite 索引表（vulcan 侧，`.vulcan/index.sqlite`）

### `files` 表

| 列 | 类型 | 说明 |
| --- | --- | --- |
| `id` | `INTEGER PRIMARY KEY` | 自增主键 |
| `relative_path` | `TEXT NOT NULL UNIQUE` | 相对位置目录的路径，索引与搜索结果的主要标识 |
| `parent_relative_path` | `TEXT NOT NULL` | 父目录的相对路径（位置目录根为空字符串），用于按 `sub_dir` 前缀过滤 |
| `name` | `TEXT NOT NULL` | 文件/文件夹名 |
| `name_lower` | `TEXT NOT NULL` | `name` 的小写形式，用于不区分大小写匹配（研究见 research.md §3） |
| `is_directory` | `INTEGER NOT NULL` | 0/1 |
| `size` | `INTEGER` | 字节数；目录为 `NULL` |
| `modified_time` | `INTEGER` | Unix 秒；读取失败为 `NULL` |
| `kind` | `TEXT` | 人类可读类型描述；目录固定为等价于「文件夹」的描述 |

索引：`CREATE INDEX idx_files_name_lower ON files(name_lower);`、`CREATE INDEX idx_files_parent ON files(parent_relative_path);`

**校验规则**：

- `relative_path` 唯一；重建/更新索引时对同一路径执行 upsert（存在则更新元数据，不存在则插入），并删除本次遍历中不再存在的历史行（处理文件被删除的情况）。
- 遍历时必须跳过 `.vulcan` 自身（对应 spec FR-016），不写入 `files` 表。
- `sub_dir` 为空字符串时表示位置目录根，匹配 `parent_relative_path = '' OR relative_path = '' `（即不做前缀限制）；非空时匹配 `relative_path = :sub_dir OR relative_path LIKE :sub_dir || '/%'`。

### 索引元信息（同库内，供「索引未完成/只读不可用」判断）

一个轻量的 `meta` 键值表（或 `files` 表旁的单独表）：

| 列 | 类型 | 说明 |
| --- | --- | --- |
| `key` | `TEXT PRIMARY KEY` | 例如 `status`、`last_indexed_at` |
| `value` | `TEXT` | `status` 取值：`in_progress` / `ready` / `failed` |

`status = in_progress` 期间到达的 `Search` 请求，`SearchResponse.index_in_progress` 置为 `true`（对应 FR-009/FR-012）。

## 2. gRPC 消息（vulcan ↔ Kepler，完整定义见 `contracts/vulcan.proto`）

| 消息 | 字段 | 对应 sqlite/Swift |
| --- | --- | --- |
| `IndexRequest` | `location_path` | 位置目录绝对路径（`SavedFolder.path` 还原后的实际路径） |
| `IndexResponse` | `success`、`error_code`、`message`、`indexed_file_count` | `error_code` 对应 `ErrorCode` 枚举，驱动 Kepler 的 FR-013/FR-017 错误提示 |
| `SearchRequest` | `location_path`、`sub_dir`、`keyword`、`sort_by`、`ascending` | `sort_by ∈ {"name","size","modified","kind"}`，仅决定 vulcan 返回结果的默认顺序（FR-014 已明确排序在 Kepler 本地进行，此字段非强制使用） |
| `SearchResultItem` | `name`、`relative_path`、`is_directory`、`size`、`modified_time`、`kind` | 逐字段对应 `files` 表同名列 |
| `SearchResponse` | `success`、`error_code`、`message`、`items`（repeated）、`has_more`、`index_in_progress` | `items` 至多 200 条；`has_more`/`index_in_progress` 对应 FR-008/FR-009 |
| `ErrorCode`（枚举） | `ERROR_CODE_OK`/`ERROR_CODE_INVALID_ARGUMENT`/`ERROR_CODE_LOCATION_READONLY`/`ERROR_CODE_INDEX_IN_PROGRESS`/`ERROR_CODE_INDEX_NOT_READY`/`ERROR_CODE_INTERNAL_ERROR` | `ERROR_CODE_LOCATION_READONLY` 对应 FR-017；其余对应 FR-013 |

## 3. Kepler 侧内存状态（`PSMainPage` 新增 `@State`）

| 状态 | 类型 | 说明 |
| --- | --- | --- |
| `isSearchFieldExpanded` | `Bool` | 工具栏搜索框是否处于展开状态（FR-005） |
| `searchKeyword` | `String` | 用户输入的关键词 |
| `searchResults` | `[FileItem]` | 由 `SearchResultItem` 映射得到，复用既有 `FileItem`（见 research.md §6） |
| `searchInFlight` | `Bool` | 驱动搜索框右侧加载指示（FR-010） |
| `searchHasMore` | `Bool` | 驱动结果过多提示（FR-011） |
| `searchIndexInProgress` | `Bool` | 驱动「索引未完成」提示（FR-012），与「零结果」区分 |
| `searchErrorMessage` / `searchErrorCode` | `String?` / `Int32?` | 驱动内容区域错误提示（FR-013） |
| `indexingLocationIDs` | `Set<PersistentIdentifier>` | 当前有进行中 `UpdateIndex` 请求的位置集合，驱动侧边栏加载图标（FR-021）与去重（FR-020） |

`SidebarFolderRow` 新增只读入参 `isIndexing: Bool`（由 `PSMainPage` 根据 `indexingLocationIDs.contains(folder.id)` 计算传入），以及新增回调 `onRemove: (SavedFolder) -> Void`、`onRefreshIndex: (SavedFolder) -> Void`（供右键菜单调用）。

## 4. 实体关系

```text
SavedFolder（既有，SwiftData）── path ──> 位置目录绝对路径
                                            │
                                            ▼
                              vulcan .vulcan/index.sqlite（files 表 + meta 表）
                                            │
                              IndexRequest/SearchRequest.location_path
                                            │
                                            ▼
                                  VulcanGRPCClient（Kepler 新增）
                                            │
                              SearchResponse.items → 映射为 [FileItem]
                                            │
                                            ▼
                    既有 ContentAreaView / FileTreeView / FileListHeaderView（Feature 006 复用）
```

`FileItem` 与 sqlite `files` 表不是同一份数据的两个副本，而是「同一份磁盘状态」在两端各自的表示：vulcan 端落库供检索，Kepler 端仅在收到 `SearchResponse` 后临时持有（内存态，随搜索结束/清空关键词而失效，不做本地缓存持久化）。
