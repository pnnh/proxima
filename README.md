# 希波万象文件资源管理器

跨平台文件管理器，混合多种技术栈，优先选用各目标平台的主流框架。本仓库为集中源码仓库（`main` 主干分支），包含 Linux、macOS、Windows、iOS 及 Web 平台的全部代码。各平台开发分支通过 `git worktree` 独立管理。

## 分支与 Worktree

| Worktree 目录 | 分支      | 说明              |
|-------------|---------|-----------------|
| `proxima/`  | `main`  | 主干分支，集成所有平台代码   |
| `macos/`    | `macos` | macOS 专属开发分支    |

## 项目结构

```
.
├── quark/              # 跨平台 C++ 基础库（MTQuark）
├── proxima/            # Linux 桌面客户端（Qt6/QML + C++）
├── content/            # Qt/QML 共享 UI 资源（页面、组件、着色器）
├── Kepler/             # iOS/macOS 原生客户端（Swift + SwiftUI）
├── Kepler.xcodeproj/   # Xcode 工程（iOS/macOS）
├── CsWinRTApp/         # Windows 客户端（C# + WinUI 3）
├── CppWinRTComponent/  # Windows C++/WinRT 原生组件
├── CppWinRTProjection/ # CsWinRT 投影工程
├── justitia/           # Web / PWA 客户端（React + TypeScript）
├── pulsar/             # C++ 后端服务
├── src/                # Rust 后端服务（Shine，Axum + Tokio）
├── euler/              # iOS 备用工程
├── macos/              # macOS 平台原生 C++ 辅助库
├── common/services/    # 跨平台共享原生服务
├── assets/             # 静态资源与模板
├── docs/               # 项目文档
├── vcpkg/              # 自定义 vcpkg 端口（含 quark）
├── CMakeLists.txt      # 根 CMake 构建入口
├── CMakePresets.json   # 各平台 CMake 预设
├── Cargo.toml          # Rust 工作区配置
└── Gliese.sln          # Visual Studio 解决方案（Windows）
```

## 各平台技术栈

### Linux — `proxima/`

| 项目      | 技术                            |
|---------|---------------------------------|
| UI 框架   | Qt 6 / QML / Qt Quick          |
| 语言      | C++23                           |
| 构建      | CMake + Ninja + vcpkg           |
| 目标平台    | Ubuntu 24.04 LTS x86\_64        |

**构建：**

```bash
cmake --preset linux
cmake --build --preset linux
cmake --install build/linux --config Debug
```

**Qt 依赖：** `Qt6::Core` `Qt6::Qml` `Qt6::Quick` `Qt6::Gui` `Qt6::QuickControls2` `Qt6::Widgets` `Qt6::QuickDialogs2` `Qt6::ShaderTools`

---

### macOS / iOS — `Kepler/`

| 项目      | 技术                                            |
|---------|-------------------------------------------------|
| UI 框架   | SwiftUI + SwiftData                             |
| 语言      | Swift 6.1（严格并发模式）                        |
| 原生库     | MTKepler（libMTKepler.dylib）、MTQuark、MTMacos |
| 构建      | Xcode / CMake（arm64）                          |
| 最低系统    | macOS 26 / iOS 14                               |

**CMake 构建原生库（macOS）：**

```bash
cmake --preset macos
cmake --build --preset macos
cmake --install build/macos --config Debug
```

**打包 XCFramework：**

```bash
xcodebuild -create-xcframework \
  -framework quantum/Frameworks/MTQuantum.framework \
  -output quantum/Frameworks/MTQuantum.xcframework
```

---

### Windows — `CsWinRTApp/` + `CppWinRTComponent/`

| 项目      | 技术                                                     |
|---------|----------------------------------------------------------|
| UI 框架   | WinUI 3（Windows App SDK 1.8）                           |
| 语言      | C# / .NET 10 + C++/WinRT                                |
| 互操作     | CsWinRT 2.2                                             |
| 构建      | Visual Studio 2026 / MSBuild                            |
| 最低系统    | Windows 10 Build 26100（x64）                            |

在 Visual Studio 中打开 `Gliese.sln` 构建。

**CMake 构建（C++ 组件）：**

```bash
cmake --preset windows
cmake --build --preset windows
```

---

### Web / PWA — `justitia/`

| 项目      | 技术                                                   |
|---------|--------------------------------------------------------|
| UI 框架   | React 19 + MUI v7                                      |
| 语言      | TypeScript                                             |
| 路由      | React Router 7                                         |
| 样式      | PandaCSS + Emotion                                     |
| 本地存储    | SQLite WASM（@sqlite.org/sqlite-wasm）+ IndexedDB       |
| 文件访问    | File System Access API                                 |
| 构建      | Vite + Rollup                                          |
| 服务端渲染   | Express + Handlebars                                   |

```bash
cd justitia
npm install
npm run dev    # 开发服务器（:5373）
npm run build  # 生产构建
```

---

### 后端服务

#### Rust — `src/`（Shine）

| 项目   | 技术                                               |
|------|----------------------------------------------------|
| Web  | Axum 0.7 + Tokio（异步）                            |
| 数据库  | PostgreSQL（tokio-postgres + bb8 连接池）            |
| 模板   | Handlebars                                         |
| 语言   | Rust 2021 Edition                                  |

```bash
cargo build
cargo run
```

#### C++ — `pulsar/`

| 项目   | 技术                                               |
|------|----------------------------------------------------|
| HTTP | 自实现路由（controllers/）                           |
| 语言   | C++23                                              |
| 构建   | CMake + vcpkg                                      |

---

## 基础库 — `quark/`（MTQuark）

跨平台 C++23 基础库，被各原生客户端和后端引用。

**模块：**

| 层级             | 内容                                          |
|----------------|-----------------------------------------------|
| `infra/http`   | HTTP 客户端、URL 解析、QueryString             |
| `infra/media`  | JSON、SVG、图像、MIME                          |
| `infra/collection` | 通用集合类型                               |
| `core/types`   | 字符串、UUID、日期时间、Email、整数、浮点、正则   |
| `core/graphics`| 颜色、坐标、矩形、立方体                        |
| `services/`    | Logger、随机数、文件系统、SQLite、Markdown、YAML |

**构建：**

```bash
cd quark
cmake --preset macos   # 或 linux / windows
cmake --build --preset macos
cmake --install build/macos --config Debug
```

**主要 vcpkg 依赖：** `spdlog` `boost-filesystem` `boost-url` `boost-uuid` `nlohmann-json` `yaml-cpp` `sqlite3` `cmark` `inja` `zlib`

---

## 环境依赖概览

| 平台      | 必要工具                                                        |
|---------|-----------------------------------------------------------------|
| Linux   | GCC 13+、CMake 3.29+、Ninja、Qt 6.11+、vcpkg                    |
| macOS   | Xcode 26+、CMake 3.29+、vcpkg、ccache、Swift 6.1                |
| Windows | Visual Studio 2026、.NET 10 SDK、Windows App SDK 1.8、vcpkg      |
| Web     | Node.js 22+、npm                                                |
| Rust    | Rust 1.80+（Cargo）、PostgreSQL                                  |

## 许可证

见 [LICENSE](LICENSE)。
