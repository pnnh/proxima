# CsWinRTApp — 文件浏览器

基于 **WinUI 3 (Windows App SDK)** 构建的桌面文件浏览器，支持图片缩略图预览、SVG 渲染、WebP 解码、HTML/文本预览，以及文件夹历史记录持久化。

---

## 功能特性

### 文件浏览
- **目录导航**：文件夹选择器选取根目录，支持双击进入子目录，返回/上级按钮导航
- **两种视图模式**：网格视图（图片缩略图卡片）与列表视图可一键切换
- **隐藏文件切换**：支持显示/隐藏以 `.`、`_` 开头或具有系统隐藏属性的文件
- **排除文件切换**：支持显示/隐藏开发产物目录（`node_modules`、`build`、`.git`、`obj` 等）
- **文件夹历史记录**：访问过的目录持久化到左侧边栏（SQLite），方便快速跳转
- **侧边栏拖拽调整宽度**：分隔条可拖动调整（范围 256–512 px）

### 文件类型支持

| 文件类型 | 网格视图 | 预览页 |
|---|---|---|
| JPG / PNG / GIF / BMP | 图片缩略图 | 图片查看器（适应窗口 / 实际大小） |
| WebP / AWEBP | 后台 ImageSharp 解码，缓存为 PNG | 同上 |
| SVG | 后台 C++/WinRT lunasvg 渲染为 PNG | 同上 |
| HTML / HTM | 文件图标 | WebView2 渲染 |
| 其他文本类型 | 文件图标 | Consolas 等宽字体预览 |
| 目录 | 文件夹图标 | — |

### 图片预览
- 适应窗口 / 实际大小两种缩放模式
- 键盘快捷键（← / → 切换同目录图片）
- 支持 SVG、WebP（经 ImageSharp 解码）

---

## 项目架构

```
CsWinRTApp/
├── App.xaml / App.xaml.cs          应用入口，全局异常处理，LogService 初始化
├── MainWindow.xaml / .cs           主窗口 Shell（仅包含 Frame 导航容器）
│
├── Models/
│   ├── GeFileInfo.cs               核心文件数据模型（路径、是否目录、转换状态标志）
│   ├── GeFileView.cs               ViewModel 包装，持有缩略图 BitmapImage，
│   │                               转发 PropertyChanged，提供 GetThumbnailAsync()
│   └── FolderItem.cs               侧边栏历史条目（FullPath + DisplayName）
│
├── Pages/
│   ├── MainPage.xaml / .cs         主文件浏览器页（网格/列表视图、侧边栏、工具栏）
│   └── PreviewPage.xaml / .cs      全屏文件预览页（图片 / SVG / HTML / 文本 / 信息面板）
│
└── Services/
    ├── FileService.cs              目录扫描、文件类型检测、后台 WebP/SVG 转换调度
    ├── FolderHistoryService.cs     SQLite 持久化访问历史（UPSERT，按最近访问降序）
    ├── SvgImageService.cs          SVG → BitmapImage（调用 C++/WinRT SvgConverter 组件）
    ├── WebPImageService.cs         WebP 解码（ImageSharp，信号量限制并发，磁盘缓存）
    └── LogService.cs               线程安全文件日志（LocalAppData/CsWinRTApp/Logs/，7天自动清理）
```

---

## 依赖项

| 依赖 | 用途 |
|---|---|
| **Microsoft.WindowsAppSDK** 1.8 | WinUI 3 框架、Windows App SDK 运行时 |
| **CppWinRTComponent** (本地项目) | 基于 [lunasvg](https://github.com/sammycage/lunasvg) 的 SVG → PNG C++/WinRT 渲染组件 |
| **SixLabors.ImageSharp** | WebP / AWEBP 解码，转存为 PNG 磁盘缓存 |
| **Microsoft.Web.WebView2** | HTML 文件预览 |
| **Microsoft.Data.Sqlite** | 文件夹访问历史持久化（LocalAppData） |
| **Microsoft.Windows.CsWinRT** | C++/WinRT 投影生成 |

---

## 环境要求

- **OS**：Windows 11（最低 build 26100）
- **SDK**：Windows App SDK 1.8+、Windows SDK 10.0.26100
- **.NET**：.NET 10（`net10.0-windows10.0.26100.0`）
- **Visual Studio**：2022 17.x 及以上，安装"使用 C++ 的桌面开发"和".NET 桌面开发"工作负载
- **架构**：仅支持 x64

---

## 构建步骤

1. 克隆仓库并进入根目录。
2. 安装 vcpkg 依赖（lunasvg 等由 `CppWinRTComponent` 引用）：
   ```
   vcpkg install
   ```
3. 用 Visual Studio 打开 `Gliese.sln`，或直接构建 `CsWinRTApp` 项目：
   ```
   dotnet build CsWinRTApp/CsWinRTApp.csproj -c Debug -r win-x64
   ```
4. 运行需打包或使用 MSIX 旁加载；开发调试可直接从 Visual Studio 按 F5 启动（自动配置 `app.manifest`）。

---

## 使用说明

1. 启动后点击工具栏 **选择目录** 按钮选取要浏览的文件夹。
2. 最近访问的目录自动出现在左侧 **文件夹历史** 侧边栏，点击即可快速切换。
3. 双击文件夹卡片（网格视图）或文件夹行（列表视图）进入子目录；**返回** / **上级** 按钮在根目录范围内向上导航。
4. 单击文件卡片 / 文件行打开预览页；预览页按 **关闭** 或系统返回键回到文件浏览器。
5. 切换 **网格视图** / **列表视图** 按钮改变文件显示方式。
6. 工具栏右侧切换按钮控制是否显示隐藏文件和开发产物排除目录。

---

## 数据存储

| 数据 | 路径 |
|---|---|
| 文件夹历史数据库 | `%LOCALAPPDATA%\CsWinRTApp\folderhistory.db` |
| WebP 转换缓存 | `%TEMP%\CsWinRTApp\ConvertedToPng\` |
| 应用日志 | `%LOCALAPPDATA%\CsWinRTApp\Logs\` |
