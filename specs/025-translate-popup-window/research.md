# Phase 0 技术研究：`MTTranslate` 独立取词翻译窗口

**Feature**: `025-translate-popup-window` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

本文档记录 `tools/translator`（`MTTranslate`）在架构拆分、本地控制通道、单例保护、跨平台窗口定位、请求防乱序及国际化同步方面的关键技术决策。

---

## 1. 应用形态与模块划分

- **Decision**: 在 `tools/translator` 下采用与 `tools/pdf` 和 `services/translator` 一致的“核心静态库 + 独立可执行应用 + 无头单元测试”三层结构：
  - `MTTranslateCore`（静态库）：纯 C++ + `Qt6::Core` + `Qt6::Gui` + `Qt6::Network`，承载核心类型、窗口几何计算（`WindowPlacement`）、翻译服务客户端（`TranslatorClient`）、本地控制 HTTP 接收端（`ControlServer`）与状态机控制器（`LookupController`）。
  - `MTTranslate`（独立 Qt Quick / QML 桌面应用）：`MACOSX_BUNDLE WIN32`，通过 `QML`（`TranslatePopupWindow.qml`）渲染紧凑竖向单窗口，不引入 `Qt6::WebEngineWidgets` 或 `sogou/workflow`。
  - `mttranslate_tests`（CTest 目标）：链接 `MTTranslateCore` 与 `Qt6::Test`，支持无窗口环境下完整验证几何计算、控制接口、查词解析与防乱序逻辑。
- **Rationale**: 将核心逻辑沉淀在 `MTTranslateCore` 可将 UI 渲染与业务/网络/几何逻辑彻底解耦，避免 CTest 依赖桌面显示服务器，同时保持轻量级二进制体积。
- **Alternatives considered**: 将所有逻辑直接写在 QML 或 `main.cpp` 中——不可测、难以维护，且无法在 CI/无头环境中通过 CTest 回归。

---

## 2. 本地控制通道协议

- **Decision**: 复用 `Qt6::Network` 的 `QTcpServer` 监听 `127.0.0.1`（默认端口 `18901`，支持 `--control-port <端口>` 及 `--control-port 0` 随机可用端口），提供极简 HTTP/1.1 + JSON 接口。
- **Rationale**:
  1. `Qt6::Network` 已随 Qt6 基础设施可用，无需为单个本地控制端引入 `sogou/workflow` 或额外第三方 HTTP 库。
  2. `QTcpServer` 运行在 Qt 主线程事件循环中，与 `LookupController` 和 QML 属性更新天然线程安全，无需跨线程加锁转发。
  3. 相比 `QLocalServer`（Unix Domain Socket），`127.0.0.1` HTTP 在 macOS/Windows/Linux 上行为一致，不存在异常退出后遗留 `.sock` 文件导致下次绑定失败的问题，且可直接用 `curl` 调试测试。
- **Alternatives considered**: `QLocalServer` 或自定义二进制协议——跨平台残留清理复杂且不利于外部快速联调；gRPC——对于单机轻量控制指令过于厚重。

---

## 3. 单例保护策略

- **Decision**: 启动时优先尝试绑定 `127.0.0.1:<controlPort>`。若绑定失败，向 `GET http://127.0.0.1:<controlPort>/health` 发起短超时探测：
  - 若响应 JSON 中 `"service"` 为 `"mt-translate"`，则发送 `POST /v1/show`（激活已有实例）后当前新进程正常退出（返回码 `0`）。
  - 若端口被非 `MTTranslate` 进程占用（探测失败或 service 不匹配），在 stderr 输出明确错误提示并以非零状态码退出。
- **Rationale**: 以控制端口占用作为天然单例锁，无需额外维护 PID 文件或共享内存锁，避免僵死锁文件问题，同时满足“重复启动时不拉起多个冲突实例”。
- **Alternatives considered**: `QLockFile` / `QSharedMemory`——在进程异常终止时可能遗留锁，且仍需额外通道通知已有实例激活窗口。

---

## 4. 三种定位模式与不抢占焦点

- **Decision**: 基于单一 `QQuickWindow`（`TranslatePopupWindow.qml`）动态管理窗口标志与位置：
  - **窗口基础标志**: `Qt::Window | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint`。自定义紧凑标题栏通过 `startSystemMove()` 支持鼠标拖拽，边框通过边缘拖动实现调整大小。
  - **Pinned（自由置顶）**: 保持 `WindowStaysOnTopHint`，允许正常获取焦点以便用户在内置输入框手动查词。
  - **FollowMouse（跟随鼠标）**: 根据外部传入 `(cursorX, cursorY)` 施加默认偏移 `(+16, +16)`；调用 `QGuiApplication::screenAt(QPoint(cursorX, cursorY))`（回退至 `primaryScreen()`）获取 `availableGeometry`，当右侧或下侧超出工作区时自动向光标另一侧翻转或裁剪进屏幕内。被动外部查词显示窗口时，不调用 `requestActivate()`，并在被动展示态结合 `Qt::WindowDoesNotAcceptFocus` 防止抢占 `MTProxima`/`MTPdf` 焦点（用户点击内部输入框时再恢复正常输入交互）。
  - **DockLeft / DockRight（主窗口吸附）**: 接收外部传入的 `anchorRect (x, y, width, height)`：
    - `DockLeft`：`x = anchor.left() - popupWidth`，`y = anchor.top()`，`height = anchor.height()`；
    - `DockRight`：`x = anchor.right() + 1`，`y = anchor.top()`，`height = anchor.height()`；
    - 若目标侧超出所在屏幕 `availableGeometry`，自动翻转至 `anchorRect` 另一侧；若两侧空间均不足，则水平裁剪到 `availableGeometry` 内部，确保窗体完整可见。
- **Rationale**: 通过纯函数 `WindowPlacement::compute()` 统一处理四边翻转与多屏 `availableGeometry` 裁剪，可 100% 在无头单元测试中覆盖所有边界。
- **Alternatives considered**: 直接依赖 QML `Popup` 组件——`Popup` 无法脱离父窗口作为独立桌面窗口跨进程定位与置顶。

---

## 5. Linux Wayland 降级策略

- **Decision**: 启动时检测 `QGuiApplication::platformName().contains("wayland", Qt::CaseInsensitive)`。当判定为 Wayland 会话时，置 `globalPositioningSupported = false`：跳过全局绝对坐标 `setPosition()`，在界面顶部展示简洁提示条说明当前会话不支持跨进程全局坐标定位，同时完整保留内置查词输入框、窗口置顶/拖动及释义展示功能。
- **Rationale**: Wayland 协议安全模型禁止普通客户端读写全局桌面坐标，提前检测并优雅降级可避免静默失效或平台警告，符合 spec FR-009 与 Edge Cases 要求。
- **Alternatives considered**: 尝试特定合成器私有协议（如 layer-shell）——碎片化严重且超出轻量跨平台工具范围。

---

## 6. 请求防乱序与超时控制

- **Decision**: `TranslatorClient` 使用 `QNetworkAccessManager` 对接 `services/translator`（默认 `http://127.0.0.1:18900`，支持 `--service-url` 覆盖）：
  - 每次发起 `POST /v1/lookup` 时递增单调 `uint64_t m_requestSeq`，若存在未完成的旧 `QNetworkReply` 则立即 `abort()`；
  - 为每次请求设置 `3000ms` 超时定时器；
  - 仅当响应到达时的 `requestId == m_requestSeq` 才更新 `LookupDisplayState`，彻底杜绝旧请求晚到覆盖新结果；
  - 区分“未命中（`found == false` -> `NotFound`）”与“连接失败/超时/5xx（`ServiceUnavailable`）”。
- **Rationale**: 悬停取词场景下外部推送频率较高，单调序号 + 主动 `abort()` 是防止闪烁与错词的最简可靠方案。
- **Alternatives considered**: 无取消队列排队——会导致大量过期查词积压并产生明显延迟。

---

## 7. 双语国际化同步

- **Decision**: 直接链接项目公共静态库 `MTI18n`，在 `tools/translator/app/main.cpp` 中复用 `LanguageManager`：调用 `applyLanguage()`、`attachEngine()`、`setContextProperty("languageManager", &languageManager)` 及 `startWatching()`，并在 `common/i18n/translations/proxima_en_US.ts` 中补充 `MTTranslate` 全部界面文案的英文翻译。
- **Rationale**: 与 `MTProxima` 及 `MTPdf` 保持完全一致的共享 INI 配置与实时监听机制，用户切换语言后无需重启 `MTTranslate` 即可即时重译。
- **Alternatives considered**: 在 `tools/translator` 内单独维护 `.ts` 文件——会割裂公共翻译资源且增加同步复杂度。

---

## 8. 测试策略

- **Decision**: 在 `tools/translator/tests/mttranslate_tests.cpp` 中使用 `Qt6::Test` 编写无头测试套件并注册为 CTest `mttranslate_tests`：
  1. `WindowPlacement`：覆盖 `Pinned`、`FollowMouse` 偏移与屏幕边缘翻转/裁剪、`DockLeft`/`DockRight` 等高贴合与溢出翻转、多屏幕 `availableGeometry` 边界；
  2. `ControlServer`：绑定随机端口（`0`），使用 `QNetworkAccessManager` 验证 `/health`、`/v1/lookup`、`/v1/anchor`、`/v1/mode`、`/v1/show`、`/v1/hide` 及 `400`/`404`/`405` 错误码；
  3. `TranslatorClient` & `LookupController`：通过本地 mock `QTcpServer` 模拟 `services/translator` 正常命中、未命中、服务离线、延迟乱序响应（验证旧请求被丢弃）；
  4. Wayland 降级标志行为验证。
- **Rationale**: 全部核心非渲染逻辑均可在秒级内自动化回归，不依赖 GUI 显示会话。
