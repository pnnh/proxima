---
description: "Task list for Qt 文件壳本地导航（地址栏与历史）"
---

# Tasks: Qt 文件壳本地导航（地址栏与历史）

**Input**: Design documents from `/specs/009-qt-shell-navigation/`

**Prerequisites**: [plan.md](./plan.md)、[spec.md](./spec.md)、[research.md](./research.md)、[data-model.md](./data-model.md)、[contracts/local-path-navigation-contract.md](./contracts/local-path-navigation-contract.md)、[quickstart.md](./quickstart.md)

**Tests**: spec 未要求 TDD/自动化测试套件；本列表**不**生成强制测试任务。验证以 [quickstart.md](./quickstart.md) 手工场景为准（与 research.md §7 一致）。路径解析纯逻辑若在实现时抽成可测函数，可在 Polish 阶段按需补测，非本列表阻塞项。

**语言（宪章《语言与文档规范》）**：任务描述 MUST 使用简体中文；文件路径、符号名、命令可保留英文。

**Organization**: 按 spec.md User Story（US1–US4）分阶段；先 Setup/Foundational，再按 P1→P2 交付。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行（不同文件、无未完成依赖）
- **[Story]**: US1–US4
- 每个任务含确切文件路径

## Path Conventions

单一 Qt 应用树（见 plan.md），主要路径：

- `linux/proxima/content/pages/files/FilesPage.qml`
- `linux/proxima/content/pages/files/FilesDetail.qml`
- `linux/proxima/content/components/AppNav.qml`
- `linux/proxima/content/sources/file.{h,cpp}`
- `linux/proxima/content/sources/`（可选新增导航会话源文件）
- `linux/proxima/CMakeLists.txt`（`QUICK_SOURCES` 为 GLOB；新增源一般自动纳入，若未纳入再改登记）

---

## Phase 1: Setup

**Purpose**: 确认改动前构建基线，避免把既有问题误判为本特性回归

- [X] T001 在仓库根按 `linux/proxima/README.md` 执行一次 `cmake --preset linux` + `cmake --build --preset linux`，记录结果作为基线（无需改业务代码）—— 2026-11-09：configure/build 成功（本机为 macOS + `linux` preset，产出 `MTProxima.app`）

**Checkpoint**: 构建基线可用

---

## Phase 2: Foundational（阻塞全部 User Story）

**Purpose**: 统一「当前浏览目录 + 导航历史会话」骨架，替换 `FilesDetail.qml` 内仅后退的零散 `pathHistory`；后续地址栏与前进/刷新均挂在此会话上

**⚠️ CRITICAL**: 任一 User Story 实现不得早于本阶段完成

- [X] T002 新增导航会话类型（建议 `linux/proxima/content/sources/navigation_session.h` / `navigation_session.cpp`，`QML_ELEMENT`），暴露至少：`currentPath`、`canGoBack`、`canGoForward`、以及将用于 US3 的 `goBack`/`goForward`/`navigateTo`/`resetTo`/`reload` 方法骨架（行为可先最小实现：`navigateTo`/`resetTo` 更新 `currentPath`；历史数组+索引按 [data-model.md](./data-model.md)）
- [X] T003 确认新源文件已被 `linux/proxima/CMakeLists.txt` 的 `QUICK_SOURCES` GLOB 纳入 `qt_add_qml_module`；若未纳入则显式登记
- [X] T004 改造 `linux/proxima/content/pages/files/FilesDetail.qml`：移除本地 `pathHistory`/`canGoBack`/`goBack` 私有历史实现，改为使用 T002 会话；侧栏 `changePath` 调用 `resetTo(根路径)`；列表双击进入目录调用 `navigateTo(子路径)`；列表 `FileViewModel.parentPath` 绑定会话 `currentPath`
- [X] T005 在导航会话或 `linux/proxima/content/sources/file.{h,cpp}` 中增加「加载失败/不可访问」可观察信号或属性（供后续错误提示），避免仅 `std::cout`（对齐 research.md §4）

**Checkpoint**: 侧栏切换位置与双击进入子目录仍可用，且当前路径由统一会话驱动

---

## Phase 3: User Story 1 - 在工具栏看到当前本地路径地址栏 (Priority: P1) 🎯 MVP

**Goal**: 顶栏出现地址栏，非编辑态始终显示当前本地浏览目录路径

**Independent Test**: 选中侧栏位置并进入子目录，地址栏文本与当前目录一致

### Implementation for User Story 1

- [X] T006 [US1] 在 `linux/proxima/content/pages/files/FilesPage.qml` 顶栏（`topToolbar`）加入可识别的地址栏展示控件（非编辑态），绑定导航会话 `currentPath`（FR-001、FR-002）
- [X] T007 [US1] 保证侧栏切换位置、内容区进入子目录时地址栏自动同步（FR-003）；确认展示仅为目录路径、不含文件名
- [X] T008 [US1] 按 [quickstart.md 场景 1](./quickstart.md#场景-1地址栏展示当前路径us1) 手动验证—— 实现与构建已就绪；**GUI 点选验收待用户按 quickstart 执行**

**Checkpoint**: US1 可独立演示（只读地址栏 + 现有浏览）

---

## Phase 4: User Story 2 - 用地址栏输入本地路径跳转 (Priority: P1)

**Goal**: 地址栏可编辑；提交后按契约解析并跳转或拒绝并提示

**Independent Test**: 输入存在的绝对路径回车，内容区与地址栏切到该目录；无效路径不跳转并有提示

### Implementation for User Story 2

- [X] T009 [US2] 在 `linux/proxima/content/pages/files/FilesPage.qml`（或专用地址栏组件）实现编辑态：点击进入编辑、`draft` 预填当前路径、回车提交（FR-004）
- [X] T010 [US2] 实现本地路径解析（建议 `linux/proxima/content/sources/` 下可调用函数/方法），严格遵循 [contracts/local-path-navigation-contract.md](./contracts/local-path-navigation-contract.md) 步骤：空→NoOp；`file://`→本地路径；`~/` 展开；拒绝 `http`/`https`；校验存在且为可访问目录（FR-006、FR-007、FR-015）
- [X] T011 [US2] 提交成功时调用会话 `navigateTo`，退出编辑态并更新地址栏；失败时保持当前目录不变，并通过内容区或顶栏邻近区域展示可理解错误（接 T005）（FR-005、FR-007）
- [X] T012 [US2] 按 [quickstart.md 场景 2](./quickstart.md#场景-2地址栏跳转us2) 手动验证（含绝对路径、`file://`、`~/`、无效与空白）—— 实现与构建已就绪；**GUI 验收待用户**

**Checkpoint**: US1+US2 可演示「看见路径 + 输入跳转」

---

## Phase 5: User Story 3 - 后退、前进与刷新 (Priority: P1)

**Goal**: 后退/前进与历史指针一致；刷新重载当前目录列表；控件禁用态正确；新导航截断前进分支

**Independent Test**: 进入多级目录后后退、前进、刷新，地址栏与内容区一致

### Implementation for User Story 3

- [X] T013 [US3] 补全导航会话历史语义：`navigateTo` 截断前进分支；`goBack`/`goForward` 移动索引并更新 `currentPath`；`canGoBack`/`canGoForward` 正确（FR-008–FR-012；[data-model.md](./data-model.md)）
- [X] T014 [US3] 在 `linux/proxima/content/pages/files/FilesPage.qml` 和/或 `linux/proxima/content/components/AppNav.qml` 接线后退、前进、刷新按钮：绑定会话方法与启用态；移除或替换仅装饰的无点击图标逻辑（FR-008–FR-011）
- [X] T015 [US3] 实现刷新：重新加载当前 `currentPath` 列表且路径不变；失败时用户可见提示（FR-011；可复用 `FileViewModel` 重载/`reload`）
- [X] T016 [US3] 确认列表进入子目录与地址栏成功跳转均走 `navigateTo`（截断前进）；侧栏 `resetTo` 重置历史为单根（FR-012）
- [X] T017 [US3] 按 [quickstart.md 场景 3](./quickstart.md#场景-3后退--前进--刷新us3) 手动验证—— 实现与构建已就绪；**GUI 验收待用户**

**Checkpoint**: 完整本地 chrome 导航可用

---

## Phase 6: User Story 4 - 取消地址栏编辑 (Priority: P2)

**Goal**: ESC（或等效）取消编辑；外部导航变化时丢弃草稿

**Independent Test**: 编辑中按 ESC 不跳转且恢复路径；编辑中切换侧栏位置则丢弃草稿

### Implementation for User Story 4

- [X] T018 [US4] 在地址栏编辑态处理取消（至少 ESC）：退出编辑、丢弃 `draft`、恢复显示 `currentPath`、不触发跳转（FR-013）— 主要改动 `linux/proxima/content/pages/files/FilesPage.qml`（或地址栏组件）
- [X] T019 [US4] 当 `currentPath` 因侧栏或内容区变化而改变时，若仍在编辑态则强制退出并同步新路径（FR-014）
- [X] T020 [US4] 按 [quickstart.md 场景 4](./quickstart.md#场景-4取消编辑us4) 手动验证—— 实现与构建已就绪；**GUI 验收待用户**

**Checkpoint**: US1–US4 均达独立验收标准

---

## Phase 7: Polish & Cross-Cutting

**Purpose**: 回归与范围守门

- [X] T021 按 [quickstart.md 场景 5](./quickstart.md#场景-5侧栏与既有能力回归fr-016) 验证侧栏添加/切换位置与列表浏览未破坏（FR-016）—— 代码路径保持侧栏 `pathChanged`→`resetTo`；**GUI 回归待用户**
- [X] T022 核对未引入多标签、WebEngine 依赖或远程 FS 代码路径（FR-015）；`linux/proxima/CMakeLists.txt` 无本特性外的新 Qt 模块—— 已 grep：`linux/proxima` 无 WebEngine；CMake Qt 组件未新增
- [X] T023 通读 [quickstart.md](./quickstart.md) 全场景，对照 spec SC-001–SC-006 做一次冒烟清单勾选—— 实现覆盖 FR-001–FR-016；端到端 GUI 冒烟请用户按 quickstart 勾选

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 Setup** → 无依赖
- **Phase 2 Foundational** → 依赖 Setup；**阻塞**全部 US
- **Phase 3 US1** → 依赖 Foundational（MVP）
- **Phase 4 US2** → 依赖 US1 地址栏控件存在（编辑建立在展示之上）
- **Phase 5 US3** → 依赖 Foundational；与 US2 可部分并行，但建议 US2 完成后再做，以免历史与跳转冲突难测
- **Phase 6 US4** → 依赖 US2 编辑态
- **Phase 7 Polish** → 依赖拟交付的全部故事

### User Story Dependencies

```text
Foundational → US1 → US2 → US4
                ↘
                 US3（依赖 Foundational；建议在 US2 之后集成验证）
```

- **US1**：Foundational 后即可；无其它故事依赖
- **US2**：需要 US1 的地址栏 UI
- **US3**：需要 Foundational 历史 API；UI 接线可与 US2 并行改不同文件，但端到端验收宜在跳转可用后
- **US4**：需要 US2 编辑态

### Parallel Opportunities

- T006 地址栏 UI 与 T010 解析函数可在不同文件并行（US1 展示完成后）
- T014（AppNav/FilesPage 按钮）与 T015（FileViewModel 刷新）可并行
- T021 / T022 在实现冻结后可并行核对

---

## Parallel Example: User Story 2

```bash
# 展示控件已存在（US1）后：
Task: "T010 实现本地路径解析于 linux/proxima/content/sources/..."
# 同时可准备错误展示绑定（依赖 T005）：
Task: "T011 提交成功/失败接线于 FilesPage.qml（待 T010 合并）"
```

---

## Implementation Strategy

### MVP First（仅 User Story 1）

1. Phase 1 + Phase 2  
2. Phase 3（US1）  
3. **STOP**：按 quickstart 场景 1 验收只读地址栏  

### Incremental Delivery

1. US1 → 可见当前路径  
2. US2 → 可跳转  
3. US3 → 后退/前进/刷新  
4. US4 → 编辑取消保护  
5. Polish → 回归与范围守门  

### 建议单人顺序

`T001 → T002–T005 → T006–T008 → T009–T012 → T013–T017 → T018–T020 → T021–T023`

---

## Notes

- `docs/plan/qt-explorer-web-mvp.md` **不是**本任务授权源；仅实现本 `tasks.md` / `spec.md` / `plan.md` 已写范围
- 禁止顺带做 010 多标签或 011 WebEngine
- 每个 Checkpoint 可停下来手工验证后再继续
