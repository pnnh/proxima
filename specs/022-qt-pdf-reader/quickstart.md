# 端到端验证指南（Phase 1）：轻量级 Qt PDF 阅读器（MTPdf）与主窗口内嵌预览

**Feature**: `022-qt-pdf-reader` | **Date**: 2026-12-16 | **Spec**: [spec.md](./spec.md)

---

## 1. 前置条件

1. 目标平台已安装 Qt 6 SDK，且包含 `Qt6::Pdf` 与 `Qt6::PdfQuick` 组件（以及 `Qt6::QuickDialogs2`）。
2. 已配置对应平台的 CMake Preset（`macos` / `linux` / `windows`），且构建依赖可正常解析。
3. 准备以下测试文件：
   - 一份正常的多页本地 PDF 文件（如 `sample.pdf`）。
   - 一份路径包含中文和空格的本地 PDF 文件（如 `测试 文档.pdf`）。
   - 一份损坏或伪造后缀的 `.pdf` 文件（如将纯文本改名为 `broken.pdf`）。

---

## 2. 构建验证（SC-001）

以当前 macOS 预设为例（Linux / Windows 替换对应 preset 名称）：

```bash
cmake --preset macos
cmake --build --preset macos --target MTProxima MTPdf
```

**预期结果**：
- CMake 配置阶段成功识别 `Qt6::Pdf` 与 `Qt6::PdfQuick`。
- 两个目标 `MTProxima` 与 `MTPdf` 均编译链接成功，无缺失 QML 插件或符号错误。

---

## 3. 核心场景验收

### 场景 A：主窗口内嵌 PDF 预览与工具栏缩放（US1 / SC-002）
1. 启动 `MTProxima`。
2. 在文件列表中双击 `sample.pdf`（或通过地址栏输入其本地路径）。
3. **验证**：主窗口预览区直接渲染 PDF 页面内容（非文件信息页）。
4. **验证**：顶部上下文工具栏切换为 `PDF` 模式，显示“缩小”、“放大”按钮以及右侧的“在独立窗口中打开”图标按钮。
5. 依次点击“放大”、“缩小”按钮。
6. **验证**：PDF 页面随之放大和缩小。

### 场景 B：一键在独立窗口打开与进程隔离（US3 / SC-003）
1. 在场景 A 预览状态，点击上下文工具栏右侧的“在独立窗口中打开”图标按钮。
2. **验证**：弹出独立的 `MTPdf` 窗口并直接显示 `sample.pdf`。
3. 回到 `MTProxima` 切换到另一份 PDF（或再次点击该图标按钮）。
4. **验证**：新打开第二个独立 `MTPdf` 窗口，第一个独立窗口保持不变。
5. 关闭 `MTProxima` 主窗口。
6. **验证**：已打开的 `MTPdf` 独立窗口继续正常运行，未随主窗口退出。

### 场景 C：独立运行 `MTPdf` — 空状态、命令行与 macOS Finder（US2 / SC-004）
1. **无参数启动**（直接双击 `MTPdf` 可执行文件或 `MTPdf.app`）：
   - **验证**：窗口中央显示提示，引导用户点击打开并选择 PDF 文件；点击后在文件选择器中选择 `sample.pdf`，窗口加载并显示内容；工具栏具备“缩小”与“放大”功能。
2. **命令行传参启动**（例如 `./MTPdf "/path/to/测试 文档.pdf"` 或 `open -a MTPdf.app --args "/path/to/sample.pdf"`）：
   - **验证**：跳过中央引导，直接加载并渲染该 PDF 内容。
3. **macOS Finder 打开与多窗口**：
   - 在 Finder 中右键 `.pdf` 文件 -> `打开方式` -> 选择 `MTPdf.app`（或双击关联文件）。
   - **验证**：`MTPdf` 直接打开并渲染该文件；在 Finder 中再次对另一份 PDF 执行相同操作时，新开一个独立窗口显示新文件。

### 场景 D：异常与边界用例（SC-005）
1. 在 `MTProxima` 内嵌预览或 `MTPdf` 命令行中打开 `broken.pdf` 或不存在的文件路径。
2. **验证**：程序不闪退、不白屏卡死，界面给出明确的错误提示。
3. 验证包含中文与空格路径的 PDF 文件在所有入口（内嵌、独立启动、工具栏外链打开）均正常加载。
