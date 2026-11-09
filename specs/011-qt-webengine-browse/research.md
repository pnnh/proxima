# Research: 011 WebEngine 浏览

## 1. 统一历史 vs WebEngine 自带历史

**Decision**: 以 `NavigationSession` 统一历史为准（每项含 kind+uri）；chrome 后退/前进只走该栈。页内导航通过 URL 变化回调写入统一历史。

**Rationale**: FR-003 要求文件↔网页连贯；双栈易不一致。

**Alternatives**: 网页模式完全委托 WebEngine history — 无法干净退回 file 项，拒绝。

## 2. CMake 开关

**Decision**: `option(PROXIMA_ENABLE_WEBENGINE ON)`；`find_package(WebEngineQuick)` 失败则强制 OFF 并 WARNING。

**Rationale**: FR-006/Assumptions。

## 3. QML 条件依赖

**Decision**: 仅当开关 ON 时把 `WebPane.qml` 加入 `QML_FILES`；`main` 注入 `proximaWebEngineEnabled`；FilesPage 用 Loader 按开关加载网页层。

**Rationale**: 关闭时避免 `import QtWebEngine` 导致模块解析失败。

## 4. 初始化顺序

**Decision**: 启用时在创建 `QApplication` **之前**调用 `QtWebEngineQuick::initialize()`。

**Rationale**: Qt 文档要求；否则运行期异常。

## 5. 侧栏与网页模式

**Decision**: 侧栏 `resetTo` 将活动会话切回 `file` 并打开位置根（FR-008）。
