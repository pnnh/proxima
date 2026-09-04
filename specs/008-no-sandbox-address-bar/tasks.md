---

description: "Task list template for feature implementation"
---

# Tasks: 取消沙盒模式并新增地址栏导航

**Input**: Design documents from `/specs/008-no-sandbox-address-bar/`

**Prerequisites**: [plan.md](./plan.md)、[spec.md](./spec.md)、[research.md](./research.md)、[data-model.md](./data-model.md)、[contracts/address-bar-input-contract.md](./contracts/address-bar-input-contract.md)、[quickstart.md](./quickstart.md)

**Tests**: `macos/kepler` 当前无 XCTest target（research.md §8 已确认不新增），本特性不生成自动化测试任务；验证以 quickstart.md 场景为准，各阶段末尾对应一个手动验证任务。

**语言（宪章《语言与文档规范》）**：任务描述 MUST 使用简体中文；文件路径、符号名、命令可保留英文。

**Organization**: 任务按 spec.md 中的 User Story（P1/P1/P2/P2/P3）分阶段组织。

## Format: `[ID] [P?] [Story] Description`

- **[P]**: 可并行执行（不同文件、无依赖）
- **[Story]**: 所属 User Story（US1–US5）
- 每个任务均给出确切文件路径

## Path Conventions

单一 macOS 原生应用工程（plan.md Project Structure），无 `src/`/`tests/` 顶层目录；改动集中于：

- `macos/kepler/Kepler/Kepler.entitlements`
- `macos/kepler/Kepler.xcodeproj/project.pbxproj`
- `macos/kepler/Kepler/Pages/MainPage.swift`

---

## Phase 1: Setup

**Purpose**：确认改动前的基线状态，避免把既有问题误判为本特性引入的回归

- [X] T001 在 `macos/kepler` 执行一次 Debug 构建并记录结果，作为后续改动前的基线（`xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug build`，无需修改任何文件）—— BUILD SUCCEEDED（2026-09-04 基线记录）

**Checkpoint**：构建基线确认可用，可以开始后续阶段

---

## Phase 2: Foundational（阻塞 US2–US5；US1 与本阶段相互独立，可并行开展）

**Purpose**：地址栏组件共用的最小状态骨架，US2、US3、US4、US5 均依赖它；US1（沙盒移除）不依赖本阶段，可与本阶段并行

**⚠️ CRITICAL**：US2–US5 的任务不得早于本阶段完成开始；US1 不受此约束

- [X] T002 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中新增 `@State private var isAddressBarEditing: Bool = false` 与 `@State private var addressBarDraft: String = ""`（对应 [data-model.md](./data-model.md) 地址栏编辑状态）
- [X] T003 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `PSMainPage` 中新增只读计算属性 `virtualPathText`：依据 `currentDirectory`、`selectedFolderID`、`savedFolders` 派生"<位置>/子目录1/子目录2"格式字符串；当前目录等于位置根目录时仅返回位置名称；无选中位置时返回空字符串（对应 FR-005、FR-007，[research.md §6](./research.md#6-虚拟路径解析算法)展示方向）

**Checkpoint**：地址栏状态骨架就绪，US2–US5 可以开始

---

## Phase 3: User Story 1 - 取消沙盒运行限制 (Priority: P1)

**Goal**：应用不再声明依赖 App Sandbox 授权范围，不再以 App Store 沙盒审核为分发约束目标

**Independent Test**：对一个未通过"位置"选择器收藏、但用户本身对其有系统读写权限的目录尝试访问，应用不因自身沙盒限制而拒绝

- [X] T004 [P] [US1] 编辑 `macos/kepler/Kepler/Kepler.entitlements`：移除 `com.apple.security.app-sandbox`、`com.apple.security.files.user-selected.read-only` 及两条 `com.apple.security.temporary-exception.files.home-relative-path.read-only` 键；保留 `com.apple.security.cs.disable-library-validation` 不变（FR-001，[research.md §2](./research.md#2-无沙盒切换的具体落点当前构建配置已处于哪个状态)）
- [X] T005 [P] [US1] 核对 `macos/kepler/Kepler.xcodeproj/project.pbxproj` 的 Debug 与 Release 配置：确认均无 `ENABLE_APP_SANDBOX` 设置、`CODE_SIGN_ENTITLEMENTS` 均为空字符串（FR-001/FR-002 在构建层已满足，仅需确认未发生回归，不修改文件；[research.md §2](./research.md#2-无沙盒切换的具体落点当前构建配置已处于哪个状态)/[§3](./research.md#3-分发目标调整fr-002的落点)）—— 已核对，两处均符合
- [X] T006 [US1] 按 [quickstart.md 场景1](./quickstart.md#场景-1无沙盒运行对应-us1fr-001fr-002)手动验证：应用可正常访问未收藏目录，且不出现沙盒拒绝类错误（依赖 T004）—— 已完成可自动化部分：构建成功、entitlements 确认不再声明 app-sandbox、应用可正常启动并运行（冒烟测试，无崩溃）；**GUI 交互式点选验证需用户在 Xcode/Finder 中手动完成**（Claude 无法驱动 SwiftUI 界面交互）

**Checkpoint**：User Story 1 可独立验证通过，且不影响 US2–US5

---

## Phase 4: User Story 2 - 地址栏展示虚拟路径并替代目录标题 (Priority: P1) 🎯 MVP 起点

**Goal**：主窗口工具栏不再显示居中静态目录标题，改为在"返回"按钮旁靠左显示只读虚拟路径

**Independent Test**：在侧边栏选择一个"位置"并逐级进入子目录，验证工具栏旧标题消失、地址栏出现在返回按钮旁并正确展示虚拟路径

### Implementation for User Story 2

- [X] T007 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中移除 `ToolbarItem(placement: .principal)` 承载 `principalTitle` 的旧标题项（FR-003；对应现有 MainPage.swift:454-477）—— 已移除，`principalTitle` 计算属性也一并删除（改动后已无引用）
- [X] T008 [US2] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的 `ToolbarItemGroup(placement: .navigation)` 内、既有返回/前进/上级按钮之后新增地址栏视图，非编辑态渲染只读 `Text(virtualPathText)`（FR-004–FR-007，[research.md §4](./research.md#4-地址栏-ui-承载位置与编辑态实现方式)；依赖 T002、T003、T007）—— 实现为紧随其后的独立 `ToolbarItem(placement: .navigation)`（与既有 ToolbarItemGroup 同一 placement，视觉效果等价，内部实现细节）
- [X] T009 [US2] 确认 `.textPreview`/`.imagePreview`/`.textEdit` 三种 `panelState` 下地址栏仍显示当前文件所在目录的虚拟路径、不显示文件名（FR-006；`virtualPathText` 已基于 `currentDirectory` 派生，无需额外分支，仅需核实 `currentDirectory` 在这三种状态下未被清空）—— 已核实 `openFile`/`backToDirectory` 均不触碰 `currentDirectory`
- [X] T010 [US2] 确认地址栏在侧边栏切换"位置"（`navigateToSavedFolder`）、内容区导航进入/返回子目录（`navigateInto`/`goBack`/`goForward`/`goUp`）时自动同步展示（FR-017；`virtualPathText` 为派生计算属性，随 SwiftUI 状态变化自动重渲染，仅需核实无遗漏分支）—— 已核实全部导航函数均更新 `currentDirectory`/`selectedFolderID`
- [ ] T011 [US2] 按 [quickstart.md 场景2](./quickstart.md#场景-2地址栏替代目录标题对应-us2fr-003fr-007)手动验证（依赖 T007-T010）—— **待用户在 Xcode/Finder 中交互验证**（Claude 无法驱动 SwiftUI 界面点击/输入；已完成的自动化前置条件：整体构建成功，见 T024 说明）

**Checkpoint**：User Story 1 + 2 已完成 → MVP（工具栏改造 + 无沙盒基础）可演示

---

## Phase 5: User Story 3 - 在已知位置内通过地址栏输入虚拟路径跳转 (Priority: P2)

**Goal**：点击地址栏可编辑，输入已收藏位置下的虚拟路径并回车即可跳转

**Independent Test**：点击地址栏、输入一个已收藏位置下真实存在的多级子目录虚拟路径并回车，验证内容区切换且地址栏同步更新

### Implementation for User Story 3

- [X] T012 [US3] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中将地址栏非编辑态文本改为可点击：点击后 `addressBarDraft = virtualPathText`、`isAddressBarEditing = true`，渲染 `TextField("", text: $addressBarDraft)` 替代只读文本（FR-008，[research.md §5](./research.md#5-编辑态切换与-esc-取消的实现方式复用既有可靠先例)；依赖 T002、T008）
- [X] T013 [US3] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中实现地址栏输入解析函数（对应 [contracts/address-bar-input-contract.md](./contracts/address-bar-input-contract.md) 步骤1–2、4–7）：空输入 no-op；首段与 `savedFolders`（`@Query(sort: \SavedFolder.addedAt)` 顺序）中某项 `displayName` 精确匹配（区分大小写）时取首个匹配项为起点；子目录段中出现 `"."`/`".."` 或非法控制字符则拒绝；目标不存在或非目录则拒绝；否则调用既有 `navigateInto(_:)`（FR-009、FR-010、FR-012、FR-014、FR-019）—— 实现为 `parseAddressBarInput(_:) -> AddressBarParseResult`
- [X] T014 [US3] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中为地址栏 `TextField` 接入 `onSubmit`：调用 T013 解析函数；解析为 `NavigateTo` 时执行跳转并令 `isAddressBarEditing = false`（FR-016）—— `navigateInto(_:)` 内新增 `discardAddressBarEditing()` 统一处理退出编辑态
- [X] T015 [US3] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中处理 T013 返回 `RejectWithContentAreaError` 的情形：在内容区域显示对应错误提示，`isAddressBarEditing` 保持 `true`、`currentDirectory` 不变（对应 contracts 表；FR-012、FR-014、FR-019）—— 复用既有 `searchHintBar(_:)` 展示 `addressBarErrorMessage`
- [X] T016 [US3] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 中为 `currentDirectory`/`selectedFolderID` 的变化（侧边栏切换位置、内容区导航）新增处理：若此时 `isAddressBarEditing == true`，强制丢弃 `addressBarDraft` 并置 `isAddressBarEditing = false`（FR-020，2026-09-04 澄清；依赖 T012）—— `discardAddressBarEditing()` 已接入 `navigateInto`/`goBack`/`goForward`（`goUp`/`navigateToSavedFolder` 均经由 `navigateInto` 间接覆盖）
- [ ] T017 [US3] 按 [quickstart.md 场景3](./quickstart.md#场景-3已知位置内虚拟路径跳转对应-us3fr-009fr-011fr-019)、[场景6](./quickstart.md#场景-6编辑中途外部导航强制丢弃草稿对应-fr-0202026-09-04-澄清)手动验证；场景3额外核对从回车到内容区完成切换的耗时是否在 3 秒内（SC-001）（依赖 T012-T016）—— **待用户交互验证**（代码走查已确认 `parseAddressBarInput`/`discardAddressBarEditing` 逻辑与 contracts 一致，见实现说明；实机点击/计时需人工完成）

**Checkpoint**：User Story 1–3 均可独立验证通过

---

## Phase 6: User Story 4 - 使用绝对路径跳转到未收藏的目录 (Priority: P2)

**Goal**：地址栏首段未匹配任何已收藏位置时，接受 `/` 或 `file:///` 开头的绝对路径并尝试跳转，含权限提示/错误反馈

**Independent Test**：输入一个未收藏、但系统当前用户有权限访问的绝对路径并回车，验证成功跳转；输入一个无权限的绝对路径，验证出现权限提示或错误信息

### Implementation for User Story 4

- [X] T018 [US4] 扩展 T013 的解析函数：首段未匹配任何已收藏位置时，要求整体以 `/` 或 `file:///` 开头（`file:///` 前缀等效处理为对应绝对路径），否则拒绝并提示格式错误（FR-011；对应 contracts 步骤3、8）
- [X] T019 [US4] 在 T018 的绝对路径分支中执行目标检查：不存在或非目录 → 拒绝并在内容区域报错（FR-014）；存在但当前无读权限 → 尝试发起一次文件系统访问以触发 macOS TCC 系统授权提示，无法触发时在内容区域显示明确权限错误信息（FR-013，[research.md §7](./research.md#7-无权限绝对路径的系统授权提示触发方式)）—— 实现为 `FileManager.default.contentsOfDirectory(atPath:)` 试读
- [X] T020 [US4] 在 T018 跳转成功分支中新增判定：若目标绝对路径落在某已收藏"位置"根目录范围内，展示层按虚拟路径规则显示（复用 `virtualPathText` 派生逻辑）而非原始绝对路径（FR-018）—— `virtualPathText` 已改为扫描全部 `savedFolders` 找前缀匹配项（而非仅 `selectedFolderID`），天然覆盖此情形；副作用：跨位置跳转后侧边栏高亮（`selectedFolderID`）不随之更新，spec 未要求同步，记为范围边界
- [ ] T021 [US4] 按 [quickstart.md 场景4](./quickstart.md#场景-4绝对路径跳转到未收藏目录对应-us4fr-011fr-013)手动验证（依赖 T018-T020）—— **待用户交互验证**（需要真实的未收藏目录与无权限目录两种测试环境，且涉及系统 TCC 权限弹窗，无法由 Claude 自动化触发/确认）

**Checkpoint**：User Story 1–4 均可独立验证通过

---

## Phase 7: User Story 5 - 按 ESC 取消地址栏编辑 (Priority: P3)

**Goal**：地址栏编辑状态下按 ESC 立即取消输入，恢复显示当前实际目录的虚拟路径

**Independent Test**：点击地址栏、输入任意文本但不回车、直接按 ESC，验证内容恢复且未发生跳转

### Implementation for User Story 5

- [X] T022 [US5] 在 `macos/kepler/Kepler/Pages/MainPage.swift` 的地址栏 `TextField` 旁复用 007 特性双路径 ESC 模式：新增不可见按钮（`.keyboardShortcut(.escape, modifiers: [])`）+ `.onExitCommand`，两者均触发同一取消逻辑——`addressBarDraft` 丢弃、`isAddressBarEditing = false`（不改变 `currentDirectory`）（FR-015，[research.md §5](./research.md#5-编辑态切换与-esc-取消的实现方式复用既有可靠先例)，对齐 MainPage.swift:275-290；依赖 T012）
- [ ] T023 [US5] 按 [quickstart.md 场景5](./quickstart.md#场景-5esc-取消编辑对应-us5fr-015)手动验证（依赖 T022）—— **待用户交互验证**（ESC 双路径实现与 007 特性已验证先例完全一致，见 T022 说明；实机按键验证需人工完成）

**Checkpoint**：全部 5 个 User Story 均可独立验证通过

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**：跨故事的最终核对

- [ ] T024 按 [quickstart.md](./quickstart.md) 场景1–6 完整回归一遍，确认后续阶段的改动未破坏早期阶段已验证的行为—— 已完成可自动化部分：全部改动完成后整体 Debug 构建成功（`xcodebuild ... build` BUILD SUCCEEDED，无新增编译警告），应用可正常启动（冒烟测试进程存活、非闪退）；**场景1–6 的交互式点击/输入/计时验证待用户在 Xcode 中手动完成**
- [X] T025 [P] 核对本特性未触及 `macos/kepler/Kepler/SwiftCDemo4.entitlements`、`project.pbxproj` 中未提交的 `AUTOMATION_APPLE_EVENTS`/`ENABLE_RESOURCE_ACCESS_*`/`RUNTIME_EXCEPTION_*` 等无关键值（宪章原则 V 边界核对，[research.md §2](./research.md#2-无沙盒切换的具体落点当前构建配置已处于哪个状态)已明确排除这些不在授权范围内）—— `git diff --stat` 确认：`SwiftCDemo4.entitlements` 零改动；`project.pbxproj` 的 26 行改动与会话开始前的既有未提交 diff 完全一致（本特性零新增改动）；实际改动的文件仅 `Kepler.entitlements` 与 `MainPage.swift`，与 tasks.md 声明范围一致

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**：无依赖，立即开始
- **Foundational (Phase 2)**：依赖 Phase 1 完成；**阻塞 US2–US5**（不阻塞 US1）
- **User Story 1 (Phase 3)**：仅依赖 Phase 1（Setup），**不依赖 Phase 2**，可与 Phase 2 并行开展
- **User Story 2 (Phase 4)**：依赖 Phase 2（T002/T003）；阶段内部 T008 依赖本阶段自身的 T007（先移除旧标题，再新增地址栏视图，避免同一工具栏区域重复渲染）
- **User Story 3 (Phase 5)**：依赖 Phase 4（T008，地址栏视图已存在）
- **User Story 4 (Phase 6)**：依赖 Phase 5（T013 解析函数已存在，本阶段在其基础上扩展）
- **User Story 5 (Phase 7)**：依赖 Phase 5 的 T012（编辑态已引入）
- **Polish (Phase 8)**：依赖全部 User Story 完成

### User Story Dependencies（与 spec.md 保持一致）

- **US1（P1）**：独立，不依赖其他 User Story
- **US2（P1）**：不依赖 US1——两者分别改动不同文件（US1：`Kepler.entitlements`/`project.pbxproj`；US2：`MainPage.swift`），互不冲突，可完全并行开发；T007 是 US2 阶段内部的起始任务，非跨故事依赖
- **US3（P2）**：依赖 US2 已交付的地址栏视图（在其基础上从"只读"升级为"可编辑"）
- **US4（P2）**：依赖 US3 已交付的解析函数（在其基础上扩展绝对路径分支）
- **US5（P3）**：依赖 US3 引入的编辑态（`isAddressBarEditing`/`addressBarDraft`）

> 说明：US3→US4、US3→US5 的依赖源于三者共享同一个地址栏解析/编辑状态实现（同一文件同一组状态变量），并非 spec.md 层面的业务依赖——各自的 Independent Test 仍可在对应阶段完成后独立执行，符合"每个 Story 完成后即可独立验证"的组织原则。

### Parallel Opportunities

- T004、T005（US1，分属 `Kepler.entitlements` 与 `project.pbxproj` 两个文件）可并行
- Phase 3（US1）整体可与 Phase 2（Foundational）并行开展
- T024、T025（Polish，分属"手动回归"与"边界核对"两类不重叠工作）可并行
- 除上述外，其余任务集中改动 `MainPage.swift` 同一文件，**不建议并行**，按任务编号顺序执行

---

## Parallel Example: User Story 1

```bash
# T004 与 T005 可同时进行（不同文件）：
Task: "编辑 macos/kepler/Kepler/Kepler.entitlements 移除沙盒相关键"
Task: "核对 macos/kepler/Kepler.xcodeproj/project.pbxproj 确认无 ENABLE_APP_SANDBOX 且 CODE_SIGN_ENTITLEMENTS 为空"
```

---

## Implementation Strategy

### MVP First（User Story 1 + User Story 2，均为 P1）

1. 完成 Phase 1: Setup
2. 完成 Phase 2: Foundational（可与 Phase 3 并行）
3. 完成 Phase 3: User Story 1（无沙盒）
4. 完成 Phase 4: User Story 2（地址栏替代旧标题，只读展示）
5. **STOP and VALIDATE**：按 quickstart.md 场景1、2 独立验证
6. 此时已交付本特性两个 P1 目标：无沙盒运行 + 工具栏地址栏展示（尚不可编辑）

### Incremental Delivery

1. Setup + Foundational + US1 + US2 → MVP（两个 P1 完成）
2. + US3（已知位置虚拟路径跳转）→ 独立验证 → 演示
3. + US4（绝对路径跳转到未收藏目录）→ 独立验证 → 演示
4. + US5（ESC 取消编辑）→ 独立验证 → 演示
5. + Polish → 完整回归

### 单人/单文件集中开发建议

由于本特性绝大多数任务集中在 `macos/kepler/Kepler/Pages/MainPage.swift` 单一文件（原则 V：改动集中、不新增顶层结构），并行团队策略的收益有限；建议按 Phase 顺序单线程推进，仅在 Phase 3（US1，独立文件）与 Phase 2（Foundational）之间、以及 T004/T005 之间利用并行机会。

---

## Notes

- `[P]` 任务 = 不同文件、无依赖
- `[Story]` 标签将任务映射到具体 User Story，便于追溯
- 每个 User Story 完成后均可独立验证（对应 quickstart.md 场景）
- 本特性不新增自动化测试（research.md §8）；每个 Story 的最后一个任务均为对应的 quickstart.md 手动验证
- 按 /speckit-implement 执行时，每个任务完成后建议提交一次；`/speckit-implement` 的 Boundary Report 应逐一核对本文件列出的文件路径与必要性（宪章原则 V）
