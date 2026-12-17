# 技术实现计划：`MTProxima` 与 `MTPdf` 内容区悬停取词集成

**Branch**: `026-hover-word-lookup` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/026-hover-word-lookup/spec.md`

## Summary

在 `common/hover_lookup/` 新增跨应用共享静态库 `MTHoverLookup`（`HoverLookupClient` 及无头单测 `hover_lookup_tests`），承担悬停防抖（`250ms`）、上下文截取（光标前后各 120 字符）、同词微动去重、主窗口 `anchorRect` 节流同步（`50ms`）、`MTTranslate` 健康探测与自动拉起，以及与 `127.0.0.1:18901` 的异步 HTTP/JSON 通信。分别在 `MTProxima`（文本预览 `TextPreviewPane.qml`、文件列表 `FilesDetail.qml`、网页浏览 `WebPane.qml`、工具栏开关与主窗口几何同步）与 `MTPdf`（`PdfViewer.qml` 文本层悬停取词、`PdfToolBar.qml` 开关）中以非侵入式 `HoverHandler` 接入，并在 `proxima_en_US.ts` 中补充双语文案。

## Technical Context

**Language/Version**: C++23 / QML (Qt 6) / JavaScript（仅 `WebPane` 内 `document.caretRangeFromPoint`）  
**Primary Dependencies**: Qt6 (`Core`, `Gui`, `Qml`, `Quick`, `QuickControls2`, `Network`, `PdfQuick`, `WebEngineQuick` [可选], `Test`)、`MTI18n`  
**Storage**: N/A（内存态会话状态）  
**Testing**: CTest + `Qt6::Test`（无头验证防抖、截取、去重、节流与本地 HTTP 推送）  
**Target Platform**: macOS、Windows、Linux X11（Linux Wayland 下保留查词推送并由 `MTTranslate` 承接定位降级）  
**Project Type**: 跨应用共享静态库 `MTHoverLookup` + `MTProxima` / `MTPdf` 增量集成  
**Performance Goals**: 防抖 `250ms` 后异步推送；快速划过零冗余请求；主窗口拖动节流 `50ms` 不阻塞 UI 线程  
**Constraints**: 不干扰原生选词、滚轮滚动及文件列表点击/双击/右键；无文本层 PDF/跨域网页静默跳过；`MTTranslate` 离线或缺失时主 UI 零阻塞  
**Scale/Scope**: 1 个共享库 `MTHoverLookup` + 1 个测试目标 `hover_lookup_tests` + `tools/pdf` 与 `linux/proxima` 轻量集成

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- **I. 代码简洁与职责边界**: `MTHoverLookup` 仅包含 `HoverLookupClient` 单一协调类；各内容区使用 Qt Quick 标准 `HoverHandler` 与公开 API，不引入冗余代理层。**通过**。
- **II. 本地构建与可测试性**: `hover_lookup_tests` 可在无桌面显示服务器环境下通过 mock `QTcpServer` 完整验证核心协议、防抖、截取与去重。**通过**。
- **III. 增量演进与现有架构复用**: 复用 `024`（`text`+`cursorOffset` 分词）、`025`（`127.0.0.1:18901` 控制契约）、`MTI18n` 及 `PdfLauncher` 同级目录探测模式。**通过**。
- **IV. 严格范围控制（Scope Control）**: 严守特性 3 边界，不实现图片 OCR、不跨系统全局 Hook、不修改 `services/translator` 协议、不接入 `services/magnetic`。**通过**。
- **V. 文档与代码一致**: 所有规划文档全部使用简体中文编写；协议字段与 `025/contracts/mttranslate-control-contract.md` 严格对齐。**通过**。
- **VI. 隐私与安全边界**: 仅连接 `127.0.0.1` 回环地址，网页 JS 仅读取光标下单个 `TEXT_NODE` 文本，不注入持久化脚本或外传网页内容。**通过**。

**判定程序门禁**：所有工程参数（`250ms` 防抖、`50ms` 节流、上下 120 字符截取、`1000ms`/`600ms` 超时、默认控制端口 `18901`）均属于内部实现细节且不锁定外部不可逆契约，无需 `[NEEDS CLARIFICATION]`。

**Phase 1 后复检**：`data-model.md`、`contracts/hover-lookup-bridge-contract.md` 与 `quickstart.md` 均未越出 `spec.md` 范围，Constitution Check **全部通过**。

## Project Structure

### Documentation (this feature)

```text
specs/026-hover-word-lookup/
├── plan.md                                      # 本文件（/speckit-plan 输出）
├── research.md                                  # Phase 0 技术决策记录
├── data-model.md                                # Phase 1 数据模型与状态机
├── quickstart.md                                # Phase 1 构建与联调验证指南
└── contracts/
    └── hover-lookup-bridge-contract.md          # Phase 1 QML 桥接与 HTTP 映射契约
```

### Source Code (repository root)

```text
CMakeLists.txt                                   # 新增 add_subdirectory(common/hover_lookup)，调整 tools/translator 顺序
common/
├── hover_lookup/
│   ├── CMakeLists.txt                           # 定义 MTHoverLookup 与 hover_lookup_tests
│   ├── hover_lookup_client.h / .cpp             # 防抖、上下文截取、去重、节流、HTTP 推送与拉起 MTTranslate
│   └── tests/
│       └── hover_lookup_tests.cpp               # 无头 CTest 套件
└── i18n/translations/proxima_en_US.ts           # 补充“取词”开关双语文案
tools/pdf/
├── CMakeLists.txt                               # MTPdfCore 链接 MTHoverLookup，MTPdf 注入 MTTRANSLATE_BUILD_EXECUTABLE
├── app/main.cpp                                 # 注入 hoverLookupClient 至 QML 上下文
├── app/qml/PdfMainWindow.qml                    # 向 PdfToolBar / PdfViewer 传递 hoverLookupClient
└── core/qml/
    ├── PdfToolBar.qml                           # 添加“取词”开关按钮
    └── PdfViewer.qml                            # 接入 HoverHandler + 不可见 PdfSelection 文本层取词
linux/proxima/
├── CMakeLists.txt                               # MTProxima 链接 MTHoverLookup 并注入 MTTRANSLATE_BUILD_EXECUTABLE
├── main.cpp                                     # 注入 hoverLookupClient 至 QML 上下文
└── content/
    ├── Main.qml                                 # 监听主窗口 x/y/width/height 与 visible 同步 anchorRect
    └── pages/files/
        ├── ContextualCommandBar.qml             # 右侧添加全局“取词”开关按钮（仅文件/预览页均可见）
        ├── TextPreviewPane.qml                  # TextArea 接入 HoverHandler + positionAt 取词
        ├── FilesDetail.qml                      # 文件名 Text 接入 HoverHandler 取词
        └── WebPane.qml                          # WebEngineView 接入 HoverHandler + caretRangeFromPoint 取词
```

**Structure Decision**: 通过独立的 `common/hover_lookup`（`MTHoverLookup`）承接全部跨应用取词协调与协议细节，使 `tools/pdf` 与 `linux/proxima` 仅需极少量的非侵入式 QML `HoverHandler` 与开关绑定即可完成集成。

## Complexity Tracking

> 无宪章违规。抽取 `MTHoverLookup` 是避免 `MTProxima` 与 `MTPdf` 重复实现防抖、节流、进程拉起与 HTTP 推送的最小公共单元。
