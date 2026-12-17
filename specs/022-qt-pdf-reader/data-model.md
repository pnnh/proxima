# 数据模型（Phase 1）：轻量级 Qt PDF 阅读器（MTPdf）与主窗口内嵌预览

**Feature**: `022-qt-pdf-reader` | **Date**: 2026-12-16 | **Spec**: [spec.md](./spec.md)

本特性不引入数据库表或持久化配置文件存储，所有状态均为内存运行时模型。

---

## 1. 核心实体

### 1.1 `PdfViewState`（PDF 文档视图状态）

描述单个 PDF 阅读器实例（内嵌窗格或独立窗口）的运行时文档与缩放状态。

| 字段 | 类型 | 说明 | 约束 / 校验规则 |
| :--- | :--- | :--- | :--- |
| `sourcePath` | `QString` | 本地 PDF 文件绝对路径 | 可为空（独立应用空状态）；非空时须指向可读本地文件 |
| `sourceUrl` | `QUrl` | 规范化后的本地文件 URL | 由 `QUrl::fromLocalFile(sourcePath)` 生成，兼容中文与空格路径 |
| `status` | `Enum` | 文档加载状态 | 取值：`Empty` \| `Loading` \| `Ready` \| `Error` |
| `zoomFactor` | `qreal` | 当前页面缩放倍率 | 初始值 `1.0`；有效区间 `[0.25, 4.0]`；步进倍率 `* 1.25` / `/ 1.25`（沿用 [ImagePreviewPane.qml](file:///Users/Larry/Projects/PROXIMA/proxima/linux/proxima/content/pages/files/ImagePreviewPane.qml)） |
| `errorMessage` | `QString` | 错误提示文案 | 仅在 `status == Error` 时非空，面向用户展示 |

**状态流转**：
- `Empty` → `Loading`：传入非空 `sourceUrl` 开始加载文档。
- `Loading` → `Ready`：`PdfDocument` 状态就绪（页数大于 0）。
- `Loading` → `Error`：文件不存在、无读取权限、格式损坏或 `PdfDocument` 报错；设置 `errorMessage`。
- `Ready` / `Error` → `Loading`：用户切换或重新打开其他 PDF 文件。

---

### 1.2 `LaunchContext`（应用启动上下文）

描述阅读器视图或独立应用启动时的运行模式与输入来源。

| 字段 | 类型 | 说明 | 约束 / 校验规则 |
| :--- | :--- | :--- | :--- |
| `mode` | `Enum` | 运行载体模式 | `Embedded`（内嵌于 `MTProxima`） \| `Standalone`（独立 `MTPdf` 进程） |
| `initialFilePath` | `QString` | 启动时指定的 PDF 文件路径 | 独立无参启动时为空；命令行传参或系统事件触发时为对应路径 |
| `source` | `Enum` | 独立模式下的输入触发来源 | `None` \| `CliArgument` \| `FileOpenEvent` |

**校验规则**：
- `mode == Embedded` 时，由 `NavigationSession` 驱动文档切换，工具栏显示“放大”、“缩小”及右侧“在独立窗口中打开”按钮。
- `mode == Standalone` 时，早期工具栏仅显示“放大”、“缩小”按钮；`initialFilePath` 为空时展示中央“点击打开 PDF 文件”引导视图。

---

### 1.3 `PdfWindowSession`（独立窗口实例集合）

描述 `MTPdf` 独立应用运行期维护的多窗口会话。

| 字段 | 类型 | 说明 | 约束 / 校验规则 |
| :--- | :--- | :--- | :--- |
| `windows` | `QList<QObject *>` | 当前存活的独立窗口实例列表 | 窗口关闭时自动从列表移除并释放资源 |

**行为规则**：
- 无参冷启动：创建 1 个 `status == Empty` 的窗口。
- 命令行参数启动：创建 1 个加载指定路径的窗口（若路径无效，窗口显示对应错误提示）。
- 运行中收到新文件打开请求（如 macOS `QFileOpenEvent`）：始终创建新的独立窗口实例加入 `windows`（若存在冷启动未加载任何文件的初始空窗口且尚未被用户操作，可直接填充该初始窗口，已有文档窗口绝不被覆盖）。

---

## 2. `MTProxima` 既有实体扩展

扩展 [navigation_session.h](file:///Users/Larry/Projects/PROXIMA/proxima/linux/proxima/content/sources/navigation_session.h) 中的 `NavigationSession`：
- `localMode` 新增枚举值（字符串常量）：`"pdfPreview"`（当文件扩展名不区分大小写为 `.pdf` 时命中）。
- 新增只读属性 `pdfUrl`（`QUrl`）：与 `imageUrl` 对称，在 `mode == "pdfPreview"` 时赋值为 `QUrl::fromLocalFile(info.absoluteFilePath())`，切换至其他模式或 `clearPreviewPayload()` 时清空。
