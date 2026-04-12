# Justitia — 浏览器端本地文件管理器

基于 **Vite + React + TypeScript** 构建的纯浏览器端文件资源管理器，使用 [File System Access API](https://developer.mozilla.org/en-US/docs/Web/API/File_System_API) 实现本地目录访问，无需后端服务。

## 核心功能

- **打开本地目录**：通过系统目录选择框选取根目录，自动请求只读权限
- **浏览子目录**：首页展示所选根目录下的全部子目录，以网格卡片形式呈现
- **逐级导航**：点击目录卡片进入下级目录，支持任意深度递归浏览
- **文件展示**：图片文件自动生成缩略图预览；其他文件展示文件图标与文件名
- **会话持久化**：目录句柄通过 IndexedDB 持久化，刷新页面后自动恢复上次打开的目录

## 页面路由

| 路径 | 组件 | 说明 |
|---|---|---|
| `/` 或 `/:lang` | `JAHomePage` | 首页，展示根目录下的子目录网格 |
| `/files?dirKey=...` 或 `/:lang/files?dirKey=...` | `JAFilesPage` | 目录内容页，展示子目录与文件的混合网格 |

## 项目结构

```
src/
├── main.tsx                  # 应用入口、路由配置、Service Worker 注册
├── config.ts                 # 环境配置工具函数（isDev / isTest / isProd）
├── models/
│   ├── file.ts               # PSFileModel：远程文件数据模型
│   └── protocol.ts           # 通用 API 响应类型（CommonResult / PLSelectResult 等）
├── services/
│   ├── service.ts            # 核心服务：目录打开、枚举、权限管理、IndexedDB 持久化
│   ├── directory.ts          # 远端目录数据接口（PSDirectoryModel / clientConsoleSelectDirectories）
│   ├── http.ts               # 远端文件列表接口（clientConsoleSelectFiles）
│   └── worker.ts             # Service Worker：处理后台消息与远程目录同步
├── pages/
│   ├── home/
│   │   ├── home.tsx          # 首页：管理根目录状态，协调 FilterBar 与子目录网格
│   │   ├── filter.tsx        # 顶部操作栏：「打开目录」按钮与搜索框
│   │   └── library.tsx       # 子目录网格：展示当前根目录的直接子目录
│   └── files/
│       ├── page.tsx          # 文件浏览页：从 URL 参数 dirKey 加载目标目录
│       ├── file.tsx          # 内容网格：枚举目录内容，图片预览，目录/文件图标
│       └── filter.tsx        # 文件页顶部操作栏（搜索框）
├── layout/                   # 全局布局、导航栏、主题切换、多语言切换
├── locales/                  # 多语言文本（en / zh / ja / de / fr / es / pt）
├── utils/
│   ├── file.ts               # getFileExt、isImageFile 等文件工具函数
│   └── ...
└── components/               # 公共 UI 组件（NoData、NotFound、DropMenu 等）
```

## 核心数据模型（`src/services/service.ts`）

| 类型 | 说明 |
|---|---|
| `IDirectoryEntry` | 已持久化的目录条目，包含 `FileSystemDirectoryHandle`，以 `dir-` 为前缀存入 IndexedDB |
| `IFSEntry` | 目录的直接子条目，含 `kind: 'file' \| 'directory'` 与对应文件系统 Handle |

## 核心 API（`src/services/service.ts`）

| 函数 | 说明 |
|---|---|
| `clientOpenDirectory()` | 调用 `showDirectoryPicker({mode:'read'})`，保存句柄到 IDB，返回 `IDirectoryEntry` |
| `clientSaveDirectoryEntry(entry)` | 将任意目录条目写入 IDB（用于子目录导航时持久化子目录句柄） |
| `clientGetDirectoryEntry(dirKey)` | 从 IDB 按 key 读取 `IDirectoryEntry` |
| `clientLoadDirectoryEntries()` | 读取 IDB 中全部 `dir-` 前缀的已保存目录 |
| `clientEnumerateDirectory(handle)` | 遍历目录 Handle，返回排好序的 `IFSEntry[]`（目录在前，文件在后，各自按名称排序） |
| `clientVerifyFilePermission(entry)` | 静默查询权限状态（不弹窗），返回 `boolean` |
| `clientRequestFilePermission(entry)` | 向用户请求只读权限，返回授权结果 |

## 交互流程

```
首页
 └─ 点击「打开目录」
     ├─ showDirectoryPicker 选取根目录
     ├─ 根目录句柄保存到 IndexedDB (key: dir-{name})
     └─ clientEnumerateDirectory → 过滤出子目录
         └─ 展示子目录网格（文件夹图标 + 目录名）
             └─ 点击子目录卡片
                 ├─ 子目录句柄保存到 IndexedDB (key: dir-{name}/{subName})
                 └─ 导航到 /{lang}/files?dirKey=dir-{name}/{subName}

文件页（files?dirKey=...）
 └─ 从 IndexedDB 加载 dirKey 对应的目录条目
     ├─ 若无权限 → 显示「点击授权」按钮
     └─ clientEnumerateDirectory → 展示所有子目录 + 文件
         ├─ 目录 → 文件夹图标 + 目录名，点击可继续下钻
         ├─ 图片文件 → 缩略图预览 + 文件名
         └─ 其他文件 → 文件图标 + 文件名
```

## 技术栈

| 类别 | 技术 |
|---|---|
| 构建工具 | Vite 8 + TypeScript 5 |
| UI 框架 | React 19 + MUI v7 |
| CSS | PandaCSS（原子化 CSS，`@/gen/styled/css`） |
| 路由 | React Router v7 |
| 本地持久化 | idb-keyval（IndexedDB） |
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
