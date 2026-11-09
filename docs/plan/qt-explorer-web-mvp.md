# Qt 资源管理器 + 网页浏览 MVP 计划

> 伞形产品/技术计划。正式实现授权以 Speckit `specs/<NNN>/` 产物为准；本文不替代 `spec.md` / `plan.md` / `tasks.md`。

## 1. 背景与产品定位

希波万象是跨平台文件资源管理器：各平台原生 UI + C++/Rust 公共底座（`quark` 等）。

- **Qt 应用**（[`linux/proxima/`](../../linux/proxima/)）定位为 **Linux 第一方 GUI**。
- 因 Qt 本身跨平台，且其它平台依赖同一套 C++ 公共能力，Qt 客户端也需在其它已支持 Qt 的平台上可构建运行，用于验证基础公共能力。
- 产品形态对标 Windows 11 资源管理器：**以文件管理为主**，chrome（地址栏、后退/前进、标签页等）接近完整浏览器；远期可浏览网页与远程文件系统。

**范围决策（用户确认）：**

| 编号 | 决策 |
|------|------|
| 1A | MVP = 文件管理 chrome + `http(s)` 网页浏览；**远程文件系统后置** |
| 2A | 网页 = 最小嵌入式浏览（Qt WebEngine 渲染 + 地址栏 + 后退/前进/刷新 + 多标签）；**不做**书签、下载管理、证书错误页、扩展等完整浏览器能力 |

## 2. 现状与缺口

### 2.1 代码落点

| 路径 | 说明 |
|------|------|
| [`linux/proxima/`](../../linux/proxima/) | Qt6/QML 桌面客户端（非根 README 中的根级 `proxima/`） |
| [`linux/proxima/content/`](../../linux/proxima/content/) | 共享 QML UI |
| [`quark/`](../../quark/) | 跨平台 C++ 基础库；本地列目录等 |

### 2.2 已有能力

- 主窗口（`Main.qml`）、应用路由壳（`App.qml`，默认进入 `/files`）
- 文件页侧栏收藏位置（SQLite `locations` + `LocationViewModel`）
- 本地目录列表（`FileViewModel` → `quark::filesystem::MTFileServerBusiness::selectFilesVector`）
- 文件页单层后退历史（`FilesDetail.qml` 内 `pathHistory`）
- 顶栏极简操作：添加位置、后退（[`FilesPage.qml`](../../linux/proxima/content/pages/files/FilesPage.qml)）

### 2.3 相对 Win11 资源管理器形态的缺口

| 能力 | 现状 | MVP |
|------|------|-----|
| 后退 | 文件页有 | 保留并接到统一导航 |
| 前进 / 刷新 | 无 / 图标未接线 | 做 |
| 地址栏 | 无 | 可编辑；显示路径或 URL |
| 多标签 | 无 | 每标签独立导航栈与内容类型 |
| 侧栏收藏位置 | 有 | 复用；点击在当前标签打开本地根 |
| 本地文件列表 | 基础 ListView | 保持最小可用，不重做列视图 |
| 网页浏览 | 无 WebEngine | `WebEngineView` 渲染 `http`/`https` |
| 状态栏 | 无 | 极简：当前项数 / 加载状态 |
| 远程 FS / 云盘 | 无 | **Out of Scope** |
| 剪贴板 / 右键 / 搜索 / 预览窗格 | 无或不完整 | **Out of Scope**（后续） |

行为可参考（**不可**直接当作 Qt 实现契约）：

- Kepler [`specs/008-no-sandbox-address-bar`](../../specs/008-no-sandbox-address-bar/) 地址栏语义
- WinUI [`specs/001-list-view-header`](../../specs/001-list-view-header/)、[`specs/002-file-context-menu`](../../specs/002-file-context-menu/) 列表与菜单

仓库内 **尚无** Qt shell / WebEngine 的 Speckit 特性；现有 001–008 均非本 Qt 树。

### 2.4 公共底座相关现状

- quark 文件系统：本地列举薄封装，无 VFS / 远程 provider
- quark HTTP：URL/query 工具有限；`http.h` 无可用客户端（网页渲染走 Qt WebEngine，不依赖 quark HTTP）
- Qt CMake 当前依赖：Core / Qml / Quick / Gui / QuickControls2 / Widgets / QuickDialogs2 / ShaderTools — **无 WebEngine**

## 3. MVP 目标与非目标

### 3.1 目标（可演示）

1. 资源管理器主壳具备：多标签、地址栏、后退 / 前进 / 刷新。
2. 同一地址栏可输入本地路径或 `http(s)` URL；按 scheme 切换内容视图。
3. 本地继续使用现有 `FileViewModel` + 侧栏位置；网页使用 Qt WebEngine 渲染。
4. Linux 为第一方验证平台；CMake 以 option（如 `PROXIMA_ENABLE_WEBENGINE`）控制 WebEngine；关闭时仍可编译运行本地文件管理，并在文档中说明限制。其它已支持 Qt 的平台用于验证公共底座时可编过。

### 3.2 非目标

- 远程文件系统（SFTP / SMB / WebDAV / 云盘挂载等）
- 完整浏览器产品化（书签、下载管理、证书错误页、扩展、多配置文件等）
- 重做文件列表 UX（列头、图标视图、排序、多选拖放等）
- 完善笔记 / 图片 / 密码 / UUID 等旁路页面
- 在本 MVP 内引入完整 VFS 抽象层

## 4. 架构与关键组件

```mermaid
flowchart LR
  AddressBar --> NavController
  TabBar --> TabSession
  TabSession --> NavController
  NavController -->|"file or local path"| FilePane
  NavController -->|"http or https"| WebPane
  FilePane --> FileViewModel
  FileViewModel --> QuarkFS["quark selectFilesVector"]
  WebPane --> WebEngineView
```

### 4.1 核心概念

1. **TabSession（QML/C++）**  
   每标签持有：`history[]`、`currentIndex`、`contentKind`（`file` | `web`）、当前 `uri`。

2. **NavigationController**  
   解析输入 → 规范化 URI → 推入历史 → 通知当前标签切换 `FilePane` / `WebPane`。

3. **地址栏**  
   单击进入纯文本编辑；提交时：本地路径走现有解析（可复用 quark `ResolvePath` / `file://`）；`http`/`https` 交给 WebEngine。

4. **依赖**  
   在 [`linux/proxima/CMakeLists.txt`](../../linux/proxima/CMakeLists.txt) 增加 `Qt6::WebEngineQuick`（或等价方案）；以 CMake option 门控，避免无 WebEngine 环境直接编挂。

5. **quark**  
   MVP **不**引入完整 VFS。仅在现有 `ResolvePath` + Boost.URL 不够时做最小 URI 辅助；远程 provider 接口留给后续阶段。

### 4.2 改造锚点

| 角色 | 路径 |
|------|------|
| 壳 | [`FilesPage.qml`](../../linux/proxima/content/pages/files/FilesPage.qml)、[`AppNav.qml`](../../linux/proxima/content/components/AppNav.qml)、[`App.qml`](../../linux/proxima/content/App.qml) |
| 内容 | [`FilesDetail.qml`](../../linux/proxima/content/pages/files/FilesDetail.qml)、[`file.cpp`](../../linux/proxima/content/sources/file.cpp)（`FileViewModel`） |
| 入口 / 依赖 | [`main.cpp`](../../linux/proxima/main.cpp)、[`CMakeLists.txt`](../../linux/proxima/CMakeLists.txt) |

### 4.3 与现有 `App.qml` 路由的关系

当前 `App.qml` 是多工具入口（files / notes / images / …）。MVP 以 **文件壳（Explorer chrome）** 为改造主战场，不借机重做整应用 IA。笔记等旁路页保持现状；导航模型先落在文件壳内，避免与未完成页面纠缠。

## 5. 分阶段 Speckit 路径

本文确认后，按顺序开正式特性（编号以开 spec 时仓库最新序号为准；当前最新为 **008**，故建议从 **009** 起）：

| 顺序 | 建议目录 | 可独立验证交付 |
|------|----------|----------------|
| 1 | `specs/009-qt-shell-navigation` | 地址栏 + 后退/前进/刷新 + 本地路径历史（单标签） |
| 2 | `specs/010-qt-multi-tabs` | 多标签会话；每标签独立导航栈 |
| 3 | `specs/011-qt-webengine-browse` | WebEngine 依赖与开关；`http(s)` 路由到网页视图 |

每条严格走 Speckit：

`specify` →（可选 `clarify`）→ `plan` →（可选 `checklist` / `analyze`）→ `tasks` → `implement` → `converge`

**约束：**

- 正式 FR / 任务 / 实现授权只来自对应 `specs/<NNN>/` 产物。
- 小改可更新既有 spec；大改用 supersedes 新编号（见 [`specs/README.md`](../../specs/README.md)）。
- 遵守章程：显式需求为唯一授权范围；未写入的功能不得顺带实现。

## 6. 验收标准（MVP 演示）

- [ ] 打开应用进入文件壳；侧栏仍可切换本地位置并列出目录。
- [ ] 地址栏显示当前路径；可输入本地路径跳转；后退 / 前进 / 刷新可用。
- [ ] 可新开标签；标签间导航互不干扰。
- [ ] 地址栏输入 `https://example.com` 后，当前标签切换为网页视图；可后退回同标签内的本地路径历史。
- [ ] `PROXIMA_ENABLE_WEBENGINE=OFF`（或等价）时仍可编译运行本地文件管理；文档说明网页能力不可用。

## 7. 风险

| 风险 | 说明 | 缓解 |
|------|------|------|
| WebEngine 体积与依赖 | Chromium 体积大，CI / 开发机需额外 Qt 模块 | CMake option 默认按 Linux 第一方需要开启或关闭写明；关闭路径保证可编 |
| 平台可用性 | 非 Linux 上 WebEngine 安装/链接差异 | 其它平台以「能编过 + 本地文件」验证公共底座；网页能力以 Linux 为验收主场 |
| 进程模型 | WebEngine 多进程与 Qt Quick 生命周期 | 在 011 的 plan/research 中固定初始化顺序（`main` 中 `QtWebEngineQuick::initialize` 等） |
| 与 `App.qml` 多页路由冲突 | 全局路由与壳内标签双重导航易混乱 | MVP 导航状态局限在文件壳；不把 notes 等并入同一标签模型 |
| 历史栈混用 file/web | 同栈后退语义需清晰 | 每历史项带 `contentKind` + `uri`；地址栏始终反映当前项 |

## 8. Follow-up（明确不在本 MVP）

- 远程 / 云文件系统（统一 Location + FileProvider）
- 列视图 / 排序 / 多选 / 剪贴板 / 右键菜单 / 预览窗格
- 工具栏搜索与索引（可参考 Kepler 007，但需独立 Qt spec）
- 完整浏览器能力（书签、下载、证书 UI、弹窗策略等）
- 面包屑点击式导航（地址栏 MVP 以可编辑文本为主；面包屑可后续增强）
- 修正根 README 中 `proxima/` / `content/` 路径与仓库实际 `linux/proxima/` 不一致（文档债，非本 MVP 授权范围，除非单独开任务）

## 9. 本轮文档交付说明

- 本文：[`docs/plan/qt-explorer-web-mvp.md`](qt-explorer-web-mvp.md)
- 索引：[`docs/README.md`](../README.md)

下一步人工动作：对 `009-qt-shell-navigation` 执行 `/speckit-specify`，再按第 5 节顺序推进。
