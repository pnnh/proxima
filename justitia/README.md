# Justitia — 浏览器端本地文件管理器

基于 **Vite + React + TypeScript** 构建的纯浏览器端文件资源管理器，使用 [File System Access API](https://developer.mozilla.org/en-US/docs/Web/API/File_System_API) 实现本地目录访问，无需后端服务。

## 核心功能

- **打开本地目录**：通过系统目录选择框选取根目录，自动请求只读权限
- **浏览子目录**：首页展示所选根目录下的全部子目录与文件，以网格卡片形式呈现
- **逐级导航**：**双击**目录卡片进入下级目录，支持任意深度递归浏览
- **文件预览**：**双击**文件卡片进入独立预览页面——文本文件展示只读内容，图片居中适应区域，其它文件展示图标与名称
- **文件展示**：图片文件自动生成缩略图预览；其他文件展示文件图标与文件名
- **会话持久化**：目录句柄与文件句柄通过 IndexedDB 持久化，刷新页面后自动恢复上次打开的目录
- **全文搜索（弹窗）**：顶部工具栏搜索框实时检索已索引的文件与目录，弹窗最多展示 32 条快捷结果；超过 32 条时显示「查看全部搜索结果」链接
- **独立搜索结果页**：展示最多 256 条搜索结果（超出时提示优化条件），三栏布局：左侧目录过滤（多选）、中间内容网格、右侧类型 + 大小过滤

## 页面路由

| 路径 | 组件 | 说明 |
|---|---|---|
| `/` 或 `/:lang` | `JAHomePage` | 首页，展示根目录下的子目录与文件网格；双击目录进入下级，双击文件进入预览；支持 `?dirKey=` 参数直接加载指定目录 |
| `/preview?fileKey=...` 或 `/:lang/preview?fileKey=...` | `JAFilePreviewPage` | 文件预览页，根据文件类型展示文本内容、图片或文件图标 |
| `/search?q=...` 或 `/:lang/search?q=...` | `JASearchPage` | 独立搜索结果页，三栏布局，支持目录筛选、文件类型和大小过滤 |

## 项目结构

```
src/
├── main.tsx                  # 应用入口、路由配置、SQLite Worker 初始化
├── config.ts                 # 环境配置工具函数（isDev / isTest / isProd）
├── models/
│   ├── file.ts               # PSFileModel：远程文件数据模型
│   └── protocol.ts           # 通用 API 响应类型（CommonResult / PLSelectResult 等）
├── services/
│   ├── service.ts            # 核心服务：目录打开、枚举、权限管理、IndexedDB 持久化
│   ├── search.ts             # SearchService：SQLite Worker 封装，提供全文搜索与过滤搜索
│   ├── sqlite.ts             # SQLite Web Worker：文件索引（FTS5）、大小更新、过滤搜索
│   ├── directory.ts          # 远端目录数据接口
│   ├── http.ts               # 远端文件列表接口
│   └── worker.ts             # Service Worker：处理后台消息与远程目录同步
├── pages/
│   ├── home/
│   │   ├── home.tsx          # 首页：目录状态管理、?dirKey 参数支持、背景文件大小索引
│   │   ├── filter.tsx        # 顶部操作栏：「打开目录」、返回/上级按钮、搜索框（弹窗 32 条 + 查看全部链接）
│   │   └── directory.tsx     # 内容网格：展示目录/文件卡片，双击进入目录或文件预览
│   ├── search/
│   │   └── search.tsx        # 独立搜索结果页：三栏布局、目录/类型/大小过滤、最多 256 条结果
│   └── preview/
│       └── preview.tsx       # 文件预览页：根据扩展名展示文本、图片或文件图标
├── layout/                   # 全局布局、导航栏、主题切换、多语言切换
├── locales/                  # 多语言文本（en / zh / ja / de / fr / es / pt）
├── utils/
│   ├── file.ts               # getFileExt、isImageFile、isTextFile 等文件工具函数
│   └── ...
└── components/               # 公共 UI 组件（NoData、NotFound、DropMenu 等）
```

## 核心数据模型（`src/services/service.ts`）

| 类型 | 说明 |
|---|---|
| `IDirectoryEntry` | 已持久化的目录条目，包含 `FileSystemDirectoryHandle`，以 `dir-` 为前缀存入 IndexedDB |
| `IFSEntry` | 目录的直接子条目，含 `kind: 'file' \| 'directory'` 与对应文件系统 Handle |
| `IFileEntry` | 已持久化的文件条目，包含 `FileSystemFileHandle` 与父目录 key，以 `file-` 为前缀存入 IndexedDB |

## 搜索数据模型（`src/services/search.ts`）

| 类型 / 方法 | 说明 |
|---|---|
| `ISearchResult` | SQLite 搜索结果：`id / dir_key / name / path / kind / ext / size` |
| `ISearchFilters` | 搜索过滤条件：`dirKeys?`（目录范围）、`types?`（文本/图片/其它）、`sizes?`（小/中/大）|
| `searchService.searchFiles(q, limit)` | 快速全文检索，用于顶部搜索弹窗（默认最多 50 条）|
| `searchService.searchFilesFiltered(q, filters, limit)` | 带过滤条件的全文检索，用于独立搜索结果页 |
| `searchService.updateFileSizes(sizes)` | 批量更新文件大小索引（浏览目录后后台触发）|

## SQLite 文件索引（`src/services/sqlite.ts`）

SQLite Web Worker 在内存中维护 `files` 表（含 FTS5 虚拟表）：

| 字段 | 说明 |
|---|---|
| `id` | 自增主键 |
| `dir_key` | 所属目录的 IDB key（如 `dir-Photos/2024`）|
| `name` | 文件/目录名 |
| `path` | 完整路径（`dir_key/name`）|
| `kind` | `file` 或 `directory` |
| `ext` | 文件扩展名（小写，含点）|
| `size` | 文件大小（字节）；`0` 表示尚未索引，视为「小」文件 |

大小分级（用于搜索页过滤）：小 < 100 KB · 中 100 KB–10 MB · 大 ≥ 10 MB

## 核心 API（`src/services/service.ts`）

| 函数 | 说明 |
|---|---|
| `clientOpenDirectory()` | 调用 `showDirectoryPicker({mode:'read'})`，保存句柄到 IDB，返回 `IDirectoryEntry` |
| `clientSaveDirectoryEntry(entry)` | 将任意目录条目写入 IDB（用于子目录导航时持久化子目录句柄） |
| `clientGetDirectoryEntry(dirKey)` | 从 IDB 按 key 读取 `IDirectoryEntry` |
| `clientLoadDirectoryEntries()` | 读取 IDB 中全部 `dir-` 前缀的已保存目录 |
| `clientSaveFileEntry(entry)` | 将文件条目写入 IDB（双击文件时，导航到预览页前调用） |
| `clientGetFileEntry(fileKey)` | 从 IDB 按 key 读取 `IFileEntry` |
| `clientEnumerateDirectory(handle)` | 遍历目录 Handle，返回排好序的 `IFSEntry[]`（目录在前，文件在后，各自按名称排序） |
| `clientVerifyFilePermission(entry)` | 静默查询权限状态（不弹窗），返回 `boolean` |
| `clientRequestFilePermission(entry)` | 向用户请求只读权限，返回授权结果 |

## 文件类型判断（`src/utils/file.ts`）

| 函数 | 说明 |
|---|---|
| `getFileExt(filePath)` | 获取文件扩展名（含点，小写），无扩展名时返回空字符串 |
| `isImageFile(filePath)` | 判断是否为图片文件（png / jpg / jpeg / gif / svg / webp / bmp / tiff / ico） |
| `isTextFile(filePath)` | 判断是否为文本文件（txt / md / json / ts / tsx / js / css / html / py / sh 等常见纯文本格式） |

## 交互流程

```
首页
 └─ 点击「打开目录」
     ├─ showDirectoryPicker 选取根目录
     ├─ 根目录句柄保存到 IndexedDB (key: dir-{name})
     └─ clientEnumerateDirectory → 展示目录/文件混合网格
         │   （后台异步读取文件大小并更新 SQLite 索引）
         ├─ 双击目录卡片
         │   ├─ 子目录句柄保存到 IndexedDB (key: dir-{name}/{subName})
         │   └─ 进入下级目录（原地刷新网格，面包屑更新）
         └─ 双击文件卡片
             ├─ 文件句柄保存到 IndexedDB (key: file-dir-{name}/.../{fileName})
             └─ 导航到 /{lang}/preview?fileKey=file-dir-{name}/.../{fileName}

顶部搜索框（弹窗，≤ 32 条）
 └─ 输入关键词 → SQLite FTS5 实时检索
     ├─ 结果 ≤ 32 条：直接展示，点击跳转至对应父目录
     └─ 结果 > 32 条：展示前 32 条 + 「查看全部搜索结果」链接
         └─ 点击链接 → 导航到 /{lang}/search?q={keyword}

独立搜索结果页（/{lang}/search?q=...，最多 256 条）
 ├─ 左栏：勾选目录范围（全部 / 单个目录多选）
 ├─ 中栏：搜索结果网格，双击跳转至该条目的父目录（home 页）
 └─ 右栏：过滤条件
     ├─ 文件类型：全部 / 文本 / 图片 / 其它
     └─ 文件大小：全部 / 小(< 100 KB) / 中(100 KB–10 MB) / 大(≥ 10 MB)
   (任意复选框变化立即刷新结果；超过 256 条时底部提示优化搜索条件)

文件预览页（preview?fileKey=...）
 └─ 从 IndexedDB 加载 fileKey 对应的文件条目
     ├─ 若无权限 → 显示「点击授权」按钮
     └─ 读取 FileSystemFileHandle.getFile()
         ├─ 图片文件 → 居中展示，适应内容区域（object-fit: contain）
         ├─ 文本文件 → 只读 <pre> 展示文件内容
         └─ 其它文件 → 居中展示文件图标与文件名
```

## 技术栈

| 类别 | 技术 |
|---|---|
| 构建工具 | Vite 8 + TypeScript 5 |
| UI 框架 | React 19 + MUI v7 |
| CSS | PandaCSS（原子化 CSS，`@/gen/styled/css`） |
| 路由 | React Router v7 |
| 本地持久化 | idb-keyval（IndexedDB，存储文件/目录 Handle） |
| 搜索索引 | sqlite-wasm（内存 SQLite + FTS5，存储文件元数据）|
| 文件系统 | File System Access API |
| 后台任务 | Service Worker（可选，用于远程目录同步） |

## 开发

```bash
pnpm install
pnpm dev        # 启动开发服务器 http://localhost:5373
pnpm build      # 生产构建
pnpm test       # 运行单元测试（vitest）
```

> **浏览器兼容性**：File System Access API（`showDirectoryPicker`、`FileSystemDirectoryHandle`）目前仅 Chromium 系浏览器（Chrome 86+、Edge 86+）完整支持，Firefox 和 Safari 暂不支持。
