# 快速验证指南：`MTProxima` 与 `MTPdf` 悬停取词集成（026）

**Feature**: `026-hover-word-lookup` | **Contract**: [hover-lookup-bridge-contract.md](./contracts/hover-lookup-bridge-contract.md) | **Data Model**: [data-model.md](./data-model.md)

## 1. 构建目标（macOS 示例）

```bash
cmake --preset macos
cmake --build build/macos --config Debug --target hover_lookup_tests MTPdf MTProxima MTTranslate translator_server
```

## 2. 运行无头单元测试

```bash
ctest --test-dir build/macos -R hover_lookup -V --build-config Debug
```

**预期**：`clipContext` 截取、默认关闭态、250ms 防抖合并、同查询键去重、空白/标点过滤、`anchorRect` 节流、`setEnabled(false)` 发送 `/v1/hide` 及离线非阻塞测试全部通过。

## 3. 端到端联调步骤

1. **启动词典服务（024）**：
   ```bash
   ./build/macos/services/translator/Debug/translator_server --port 18900 --dict <本地词典.sqlite或.mdx>
   ```
2. **启动 `MTProxima`（无需手动先启动 `MTTranslate`）**：
   - 打开本地文本文件或目录，点击顶部上下文工具栏或顶栏的 **“取词”** 开关开启悬停取词。
   - 确认系统自动在后台拉起 `MTTranslate`（或连接已运行的 `MTTranslate`）。
3. **验证四类内容区取词（SC-003）**：
   - **文本预览**：将鼠标悬停在英文单词或中文词组上约 250ms，确认 `MTTranslate` 显示对应词条释义。
   - **文件列表**：将鼠标悬停在文件名称文本上，确认触发查词；停在右侧空白列时不触发。
   - **PDF 预览（`MTProxima` 内嵌 & `MTPdf` 独立窗口）**：打开含文本层的 PDF，鼠标悬停在正文单词上确认取词；打开无文本层扫描版 PDF 确认静默跳过不报错。
   - **网页浏览**：在网页标签加载页面，鼠标悬停在正文文本上确认取词。
4. **验证左右吸附与关闭隐藏（SC-004, SC-005）**：
   - 在 `MTTranslate` 中切换为 **左吸附** 或 **右吸附**，拖动或缩放 `MTProxima` 主窗口，确认 `MTTranslate` 同步贴合且等高。
   - 再次点击关闭 **“取词”** 开关，确认 `MTTranslate` 自动隐藏，停止 `translator_server` 后主窗口无任何卡顿。
