# Phase 0 技术研究：`MTProxima` 与 `MTPdf` 内容区悬停取词集成

**Feature**: `026-hover-word-lookup` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

本文档记录 `common/hover_lookup`（`MTHoverLookup`）以及 `MTProxima` / `MTPdf` 四类内容区非侵入式悬停取词、防抖去重、`MTTranslate` 自动拉起与无头单测的关键技术决策。

---

## 1. 共享模块位置与依赖拓扑

- **Decision**: 在 `common/hover_lookup/` 新增静态库目标 `MTHoverLookup`（链接 `Qt6::Core`、`Qt6::Gui`、`Qt6::Network`），供 `MTPdfCore`/`MTPdf` 与 `MTProxima` 共同复用；`tools/translator` 不依赖 `MTHoverLookup`。在根目录 `CMakeLists.txt` 中将 `add_subdirectory(common/hover_lookup)` 置于 `common/i18n` 之后，并将 `add_subdirectory(tools/translator)` 置于 `tools/pdf` 之前，使 `MTPdf` 与 `MTProxima` 均可通过 `if (TARGET MTTranslate)` 注入 `MTTRANSLATE_BUILD_EXECUTABLE="$<TARGET_FILE:MTTranslate>"`。
- **Rationale**: 将防抖、截取、去重、本地 HTTP 推送与进程拉起收敛于单一公共库，避免在 `MTProxima` 与 `MTPdf` 中重复维护两套几乎相同的网络与节流逻辑；同时保持单向无环依赖。
- **Alternatives considered**: 将取词客户端放在 `tools/translator` 中——会导致 `MTPdf`/`MTProxima` 反向依赖桌面弹窗模块；分别在两处复制实现——违反 DRY 与宪章“简洁与职责边界”。

---

## 2. 悬停防抖、去重与长文本截取

- **Decision**:
  - 默认悬停防抖间隔 `250ms`（构造或 setter 可配置，便于单测使用短间隔）；
  - 主窗口 `anchorRect` 同步默认节流 `50ms`；
  - 纯函数 `clipContext(text, cursorOffset, outOffset, radius = 120)`：以 `cursorOffset` 为中心向左右各截取最多 120 个字符（若截取窗口内存在换行，优先收紧到当前行/邻近段范围），避免 512 KB 文本预览每次推送整份文档；
  - 以 `sourceType + "|" + clippedText + "|" + localOffset` 作为去重键 `queryKey`，相同键在连续微动时不重复发送；
  - 光标位置若为空白或仅标点符号，或局部文本为空，跳过发送。
- **Rationale**: 控制单次 HTTP 负载在数百字节内，消除鼠标在同一个词内小幅度晃动造成的重复查词，同时不丢弃中英上下文边界（`024` 词典服务依赖前后文完成英文单词边界切分与中文最大匹配）。
- **Alternatives considered**: 在前端各 QML 单独做分词——与 `services/translator`（024）的 `WordExtractor` 逻辑重复，且中文分词需要词典配合。

---

## 3. 四类内容区非侵入式取词机制

### 3.1 文本预览（`linux/proxima/content/pages/files/TextPreviewPane.qml`）
- **Decision**: 在只读 `TextArea` 内部附加 `HoverHandler`（`acceptedDevices: PointerDevice.Mouse`），利用 `point.position` 调用 `textArea.positionAt(x, y)` 获取字符索引 `pos`，结合 `textArea.mapToGlobal(x, y)` 获取全局坐标并上报 `hoverLookupClient.reportHover(textArea.text, pos, globalPos.x, globalPos.y, "text")`；悬停移出时调用 `cancelHover()`。
- **Rationale**: `HoverHandler` 属于 Qt Quick 旁路指针处理器，不会吞噬或干扰 `TextArea` 原有的 `selectByMouse: true` 拖拽选词和滚轮滚动。
- **Alternatives considered**: 覆盖全区域的 `MouseArea`（`hoverEnabled: true`）——容易与 `TextArea` 内部鼠标拖拽选区冲突。

### 3.2 文件列表（`linux/proxima/content/pages/files/FilesDetail.qml`）
- **Decision**: 在文件名 `Text`（`text: rowRoot.name`）内部附加 `HoverHandler`，悬停时先校验 `point.position.x <= nameText.contentWidth`（若超出实际文字宽度落到右侧空白则调用 `cancelHover()`），否则按 `Math.round((x / Math.max(1, contentWidth)) * nameText.text.length)` 估算字符偏移并上报 `sourceType: "file_list"`。
- **Rationale**: 既不干扰行尾 `rowMouse` 的单击选中、双击打开、右键菜单交互，又能精确避免光标停在空白列宽处误触发查词。
- **Alternatives considered**: 使用隐藏 `TextEdit` 计算 `positionAt`——对数百行文件列表会带来不必要的内存与布局开销。

### 3.3 PDF 内容区（`tools/pdf/core/qml/PdfViewer.qml`）
- **Decision**: 在每页 `paper` 内嵌 `HoverHandler` 与一个不可见的只读 `PdfSelection`（`id: hoverSelection; visible: false`）。当 `hoverEnabled` 开启且指针悬停在 `paper` 上时，先以光标点为中心设置小矩形 `from/to`（`±2px`）读取 `hoverSelection.text`；若为空，再以水平条带（`±40px, ±3px`）采样 `hoverSelection.text` 并取中心偏移 `Math.floor(text.length / 2)` 上报 `sourceType: "pdf"`；若仍为空（空白处或无文本层的扫描版 PDF），静默跳过。
- **Rationale**: 完全复用 `Qt6::PdfQuick` 公开 QML API `PdfSelection`，零 C++ 私有头文件依赖，同时天然支持 `MTProxima` 内嵌预览与 `MTPdf` 独立窗口两个入口。
- **Alternatives considered**: 在 C++ 中直接调用 `QPdfDocument::getSelection`——需要额外将 `QPdfDocument*` 与页面坐标转换桥接到 C++，增加耦合。

### 3.4 网页浏览区（`linux/proxima/content/pages/files/WebPane.qml`）
- **Decision**: 仅在 `PROXIMA_WEBENGINE_ENABLED` 构建下生效。使用 `HoverHandler` + 局部 `200ms` 节流 `Timer`（鼠标停止后再注入一次轻量 JS，避免高频 `runJavaScript` 跨进程 IPC）：通过 `document.caretRangeFromPoint(x, y)` 获取 `Range`，仅当 `range.startContainer.nodeType === Node.TEXT_NODE` 时提取其 `textContent` 与 `range.startOffset` 并结合 `webView.mapToGlobal(x, y)` 上报 `sourceType: "web"`；若跨域受限、抛错或非文本节点则返回 `null` 并静默跳过。
- **Rationale**: `document.caretRangeFromPoint` 是 Chromium/Blink 原生标准 API，无需向页面注入持久事件监听器或修改网页 DOM，对单页应用与静态网页均无副作用。
- **Alternatives considered**: 注入持久 `mousemove` 脚本并借助 `QWebChannel` 回传——需要额外维护 `QWebChannel` 传输对象且受 CSP 限制较多。

---

## 4. `MTTranslate` 自动拉起与异常隔离

- **Decision**: `HoverLookupClient::setEnabled(true)` 时异步向 `GET http://127.0.0.1:18901/health` 发起 600ms 超时探测：
  - 若连通，立即发送一次 `anchorRect`（如有）并进入就绪态；
  - 若不可达，参考 `PdfLauncher` 按 `appDir` 同级目录及 macOS Bundle 相对路径 → 编译期回退宏 `MTTRANSLATE_BUILD_EXECUTABLE` 顺序查找可执行文件，若存在则调用 `QProcess::startDetached(exe, {"--hidden"})`（或默认启动）拉起 `MTTranslate`；
  - 所有网络请求（`/v1/lookup`、`/v1/anchor`、`/v1/hide`）均使用 `QNetworkAccessManager` 异步发送并设置 `1000ms` 短超时，失败仅 `qCDebug` 记录，绝不阻塞主线程或弹窗提示报错。
- **Rationale**: 复用 `PdfLauncher` 已验证的三端路径解析惯例，保证构建期开发调试与打包分发期均可零配置拉起独立弹窗进程。
- **Alternatives considered**: 同步阻塞等待 `MTTranslate` 启动完成——会导致用户点击开关时主窗口短暂卡顿。

---

## 5. 测试策略

- **Decision**: 在 `common/hover_lookup/tests/hover_lookup_tests.cpp` 新增 `hover_lookup_tests`（`QTEST_GUILESS_MAIN`，链接 `MTHoverLookup` 与 `Qt6::Test`），通过本地 mock `QTcpServer` 模拟 `MTTranslate` 控制端验证：
  1. `clipContext` 长文本截断与边界偏移映射；
  2. 默认关闭态不发送任何请求；
  3. 防抖合并（250ms 内多次移动仅触发最后一次）与同查询键去重；
  4. 空白与纯标点过滤；
  5. `updateAnchor` 节流同步与 `setEnabled(false)` 发送 `/v1/hide`；
  6. 服务端离线/关闭时异步非阻塞且不崩溃。
- **Rationale**: 覆盖全部核心协调状态机与网络协议细节，无需启动 GUI 会话即可在 CTest 秒级完成回归。
