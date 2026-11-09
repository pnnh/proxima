# Research: Qt 文件壳本地导航（地址栏与历史）

**输入**：[spec.md](./spec.md)、[plan.md](./plan.md)  
**日期**: 2026-11-09

## 1. 现有文件壳导航能力

**Decision**: 以 [`FilesPage.qml`](../../linux/proxima/content/pages/files/FilesPage.qml) + [`FilesDetail.qml`](../../linux/proxima/content/pages/files/FilesDetail.qml) 为改造锚点，扩展而非重写列表。

**Rationale**: 侧栏位置切换已通过 `pathChanged` → `changePath` 重置历史；列表双击已 push 后退栈。缺口是地址栏、前进、刷新与双向历史指针。

**Alternatives considered**: 新建独立 Explorer 窗口/页面 — 超出最小改动（原则 V），拒绝。

## 2. 导航历史模型

**Decision**: 采用「有序路径数组 + 当前索引」的双向历史；新导航（非前进）截断索引之后的分支（对应 FR-012）。

**Rationale**: 当前实现仅为栈（`pathHistory` + `goBack` pop），无法前进。浏览器/资源管理器通用模型可同时满足 FR-009–FR-012。

**Alternatives considered**: 双栈（backStack/forwardStack）— 等价，任选其一作为内部实现；对外行为相同。

## 3. 路径解析与 `quark::ResolvePath` 局限

**Decision**: 提交地址栏时按契约规范化：先处理 `file://`（沿用 `FileViewModel::setParentPath` 的 `QUrl::isLocalFile` / `toLocalFile`），再对结果应用 `~/` / 必要的本地规范化；**不得**仅依赖 `ResolvePath` 单独处理 `file://` 后再期望得到本地绝对路径。

**Rationale**: [`filesystem.cpp`](../../quark/quark/services/filesystem/filesystem.cpp) 中 `ResolvePath` 在剥离 `file://` 后，若非 `~/` 或 `./`，最终 `return path` 返回的是**原始**入参而非已剥离的 `newPath`，因此 `file:///home/...` 不能单靠该函数得到本地路径。`FileViewModel` 已用 Qt URL API 弥补（[`file.cpp`](../../linux/proxima/content/sources/file.cpp)）。

**Alternatives considered**: 本特性内修改 quark `ResolvePath` 返回值 — 可能影响其它调用方，超出「仅文件壳 chrome」最小范围；若后续单独修 quark，可作为 Follow-up，不阻塞 009。

## 4. 跳转前目录校验与错误反馈

**Decision**: 在更新「当前浏览目录」之前，校验目标：存在、为目录、可列举（或至少可判定可访问）；失败则保持原目录并显示提示。刷新失败同理提示。

**Rationale**: 现有 `loadData` 在 `selectFilesVector` 失败时仅 `std::cout` 日志（[`file.cpp`](../../linux/proxima/content/sources/file.cpp)），不满足 FR-007 / SC-004 的用户可见反馈。

**Alternatives considered**: 先 `setParentPath` 再根据空列表推断失败 — 不可区分「空目录」与「失败」，且可能已改变当前路径，拒绝。

## 5. 地址栏与侧栏「位置」关系

**Decision**: 地址栏只展示/编辑本地路径；侧栏「位置」继续作为打开某根目录的快捷方式（`changePath` 语义保留：切根并重置历史）。不实现 Kepler 008 虚拟路径匹配。

**Rationale**: 009 spec Assumptions 已明确排除虚拟路径；与伞形计划本切片一致。

**Alternatives considered**: 移植 008 虚拟路径 — 超出本规格授权，留给可选后续特性。

## 6. `AppNav.qml` 现状

**Decision**: 将后退/前进（及本特性所需的刷新入口）接到真实导航会话；[`AppNav.qml`](../../linux/proxima/content/components/AppNav.qml) 当前仅为三枚无点击逻辑的图标，可改造复用或由 `FilesPage` 顶栏直接承载等效控件。

**Rationale**: 规格要求控件可用，不强制保留该组件文件形态。

**Alternatives considered**: 强制重写 AppNav 为唯一入口 — 无必要。

## 7. 测试基线

**Decision**: 路径规范化与历史指针逻辑优先加可在无 GUI 下运行的用例（扩展 `linux/proxima/tests` 或 quark 侧纯函数测试）；端到端以 [quickstart.md](./quickstart.md) 手工验收。

**Rationale**: 仓库已有 `linux/proxima/tests/files`；完整 Qt Quick UI 自动化不在本特性引入范围内。

**Alternatives considered**: 本特性引入完整 GUI 自动化框架 — 超出授权与最小范围。

## 8. 与后续 010/011 的接口预留

**Decision**: 009 导航会话仅建模「本地路径」条目；不预埋 `contentKind=web` 字段到对外契约。010/011 若需扩展，以 supersede 或新 FR 显式授权。

**Rationale**: 原则 I — 不为未授权网页浏览提前发明产品语义；避免伪抽象。

**Alternatives considered**: 提前引入 `file|web` 枚举 — 属超前设计，拒绝。
