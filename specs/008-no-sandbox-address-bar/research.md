# Phase 0 Research: 取消沙盒模式并新增地址栏导航

**输入**：[spec.md](./spec.md)（含 2026-09-04 澄清会话）、[plan.md](./plan.md) Technical Context

本阶段无遗留 `[NEEDS CLARIFICATION]`（spec.md 已在 `/speckit-clarify` 阶段全部解决）。以下记录支撑 Phase 1 设计的技术调研结论，均标注来源（宪章原则 II）。

## 1. 移除 `.principal` 标题对既有「点击空白处退出搜索」手势的影响

- **Decision**：不新增替代手势承接该行为；任由该单一手势随 `.principal` `Text` 一并移除。
- **Rationale**：007 特性（FR-024）为"关键词为空时点击标题栏空白处退出搜索"提供了 3 条冗余退出路径中的 1 条——另外两条**完全独立于 `.principal` 区域、不受本特性改动影响**：① 搜索框内放大镜图标自带 `onTapGesture { exitSearch() }`（来源：[MainPage.swift:261](../../macos/kepler/Kepler/Pages/MainPage.swift)）；② 双路径可靠 ESC（`.keyboardShortcut(.escape)` + `.onExitCommand`，来源：[MainPage.swift:275-290](../../macos/kepler/Kepler/Pages/MainPage.swift)，设计记录见 [007 research.md §10](../007-vulcan-index-search/research.md)）。用户退出空关键词搜索状态的**能力不减少**，仅少一条非必要冗余路径；按宪章判定程序 (a)–(e) 全部为否（不影响任何功能可达性），判定为内部细节（原则 IV）。
- **Alternatives considered**：
  - 将该手势移植到新地址栏的非编辑态点击处理上——会与 FR-008「点击地址栏进入编辑状态」直接冲突（同一次点击无法同时表达"进入编辑"与"退出搜索"两种意图），且 spec 未要求保留此手势，强行保留需要引入未授权的交互规则，违反原则 I，故不采用。
  - 保留一个不可见的占位视图专门承接该手势——增加不必要的复杂度换取一条本就冗余的路径，不符合宪章"简洁"取向的既有代码惯例（[CLAUDE.md](../../CLAUDE.md) 桥接的 AGENTS.md「简洁优先」），故不采用。

## 2. 无沙盒切换的具体落点：当前构建配置已处于哪个状态

- **Decision**：仅编辑 `Kepler.entitlements` 内容（移除 `com.apple.security.app-sandbox`、`com.apple.security.files.user-selected.read-only`、两条 `temporary-exception.files.home-relative-path.read-only`），保留 `com.apple.security.cs.disable-library-validation`（与 App Sandbox 无关，服务于 MTGravity 动态库加载，不在 FR-001/FR-002 授权范围内，不触碰）；不修改 `project.pbxproj` 的 `CODE_SIGN_ENTITLEMENTS`（继续保持空字符串）。
- **Rationale**：核实事实（来源：`grep -n 'ENABLE_APP_SANDBOX\|SystemCapabilities' macos/kepler/Kepler.xcodeproj/project.pbxproj` 零匹配；`CODE_SIGN_ENTITLEMENTS = ""`，来源：[project.pbxproj:431,496](../../macos/kepler/Kepler.xcodeproj/project.pbxproj)）：当前构建既未启用 Xcode 现代「App Sandbox」勾选能力（`ENABLE_APP_SANDBOX` 缺失即视为关闭），也未把任何 `.entitlements` 文件签入构建产物（`CODE_SIGN_ENTITLEMENTS` 为空）——即**当前实际构建产物已经不带 App Sandbox 授权**，FR-001「以无沙盒模式运行」在构建配置层面已经成立。唯一与 spec 明确要求（FR-001「不再声明依赖沙盒授权范围」）不符的是：`Kepler.entitlements` **文件内容**仍静态声明 `app-sandbox = true` 等沙盒专属键——这是死配置，但仍构成"声明依赖沙盒授权范围"的字面表述，与 FR-001 冲突，须清理。`SwiftCDemo4.entitlements` 未被任何 target 引用（来源：`grep -n '\.entitlements"' project.pbxproj` 零匹配），与 Kepler target 无关，不在本特性范围内处理。
- **Alternatives considered**：
  - 直接删除 `Kepler.entitlements` 文件——文件内容此后不会再被构建使用，但删除已入库文件是比编辑内容更大的 diff 意图变化，且若未来 `CODE_SIGN_ENTITLEMENTS` 被重新指回该文件（例如切回旧版 Xcode 或手动配置），文件内容仍应保持真实；编辑优于删除，予以否决删除方案。
  - 顺带整理未提交 diff 中新增的 `AUTOMATION_APPLE_EVENTS`/`ENABLE_RESOURCE_ACCESS_*`/`RUNTIME_EXCEPTION_*` 等 Hardened Runtime 细粒度键——这些键与 App Sandbox 能力无直接关系（Hardened Runtime 与 App Sandbox 是 macOS 两套独立的运行时保护机制），且来源不明（推测系 Xcode 26 自动写入），FR-001/FR-002 未授权改动它们，按原则 V「不得修改与本需求无必要关系的既有配置」不处理，留待用户后续单独决策。

## 3. 分发目标调整（FR-002）的落点

- **Decision**：确认无需改动 `PRODUCT_BUNDLE_IDENTIFIER`、`CODE_SIGN_STYLE = Automatic` 等现有签名配置；FR-002「不再以 App Store 沙盒审核为约束目标」在当前"未声明 App Sandbox"的构建状态下已经成立，无需额外的工程配置变更。
- **Rationale**：App Store 分发的强制前提正是 App Sandbox 授权（Apple 政策要求），当前构建已不满足该前提，即已经不再具备 App Store 可分发的资格，与 FR-002 的表述一致；不存在需要新增的"反向配置"。
- **Alternatives considered**：N/A（该项为确认性调研，无需要在多个方案间取舍）。

## 4. 地址栏 UI 承载位置与编辑态实现方式

- **Decision**：将现有 `ToolbarItem(placement: .principal)`（[MainPage.swift:454-477](../../macos/kepler/Kepler/Pages/MainPage.swift)，承载 `principalTitle` 静态文本）整体移除；在 `ToolbarItemGroup(placement: .navigation)`（[MainPage.swift:424-451](../../macos/kepler/Kepler/Pages/MainPage.swift)，当前承载返回/前进/上级目录按钮）内、既有导航按钮之后追加地址栏视图，使其与「返回」按钮同组、紧邻显示，天然满足 FR-004「靠左对齐、紧邻返回按钮区域」。
- **Rationale**：`.navigation` 组已经是 macOS 工具栏的最左侧分组（NSToolbar 的 leading 区域），复用同一 `ToolbarItemGroup` 无需引入新的分组或手动布局计算即可获得"紧邻返回按钮"的效果；与 spec FR-004 的表述直接对应，且不改变现有 `.directory` / `.textPreview` / `.imagePreview` / `.textEdit` 四态下 `.navigation` 组按钮的既有切换逻辑（[MainPage.swift:425-450](../../macos/kepler/Kepler/Pages/MainPage.swift)）。
- **Alternatives considered**：
  - 保留独立的 `.principal` 分组承载地址栏——`.principal` 在 NSToolbar 语义下是居中占位，与 FR-004「靠左对齐」的要求直接冲突，予以否决。

## 5. 编辑态切换与 ESC 取消的实现方式（复用既有可靠先例）

- **Decision**：地址栏编辑态使用 `@State private var isAddressBarEditing: Bool` + `@State private var addressBarDraft: String` 承载草稿文本；非编辑态渲染只读 `Text`（点击后进入编辑态、`addressBarDraft` 预填当前虚拟路径），编辑态渲染 `TextField`（`onSubmit` 提交解析、`.keyboardShortcut(.escape, modifiers: [])` 隐藏按钮 + `.onExitCommand` 双路径取消），与 007 特性搜索框的既有 ESC 处理模式（[MainPage.swift:275-290](../../macos/kepler/Kepler/Pages/MainPage.swift)，设计依据见 [007 research.md §10](../007-vulcan-index-search/research.md)）完全一致。
- **Rationale**：该模式已在同一工具栏内被验证可靠（"SwiftUI 工具栏项由独立 NSHostingView 承载，`.onExitCommand` 责任链传播不总是可靠"——[007 research.md §10](../007-vulcan-index-search/research.md)），直接复用避免重新踩同一个已知坑，符合宪章原则 II「已存在的同类实现取值可以沿用」。
- **Alternatives considered**：
  - 仅使用 `.onExitCommand` 单一路径——与 007 已验证的可靠性结论矛盾，予以否决。

## 6. 虚拟路径解析算法

- **Decision**：解析函数（伪代码，非最终实现）：
  1. 按 `"/"` 切分用户输入为路径段数组 `segments`。
  2. 若 `segments` 为空（输入为空白）→ no-op（Constitution Check 已记录的内部细节默认）。
  3. 若 `segments[0]` 与某个 `savedFolders` 项的 `displayName` 精确匹配（区分大小写，`==`）→ 取 `savedFolders` 中**第一个**满足该条件的项（FR-010，保持 `@Query(sort: \SavedFolder.addedAt)` 现有列表顺序，不额外排序）为起点，`segments[1...]` 为子目录段。
  4. 否则 → 整个输入按 FR-011 规则要求为 `"/"` 或 `"file:///"` 前缀的绝对路径；均不满足则拒绝（格式错误，FR-011）。
  5. 对步骤 3 的子目录段逐一校验：任一段等于 `"."` 或 `".."` → 拒绝（FR-019）；任一段包含 NUL 字符或非法控制字符 → 拒绝（FR-012）。
  6. 校验通过后拼接为 `URL`（起点根目录 + 子目录段），交由既有 `navigateInto(_:)`（[MainPage.swift:864](../../macos/kepler/Kepler/Pages/MainPage.swift)）完成实际目录切换（文件是否存在/是否为目录的判定复用 `FileManager` 检查，对应 FR-014）。
- **Rationale**：直接对应 FR-009–FR-012、FR-019 的逐字表述，复用现有 `navigateInto` 完成实际状态切换，不重复实现历史/前进逻辑。
- **Alternatives considered**：
  - 用 `NSString.standardizingPath` 或 `URL` 自带的路径规范化（会自动折叠 `..`）来处理子目录段——会与 FR-019「一律拒绝 `.`/`..`」矛盾（规范化会静默"吃掉" `..` 而非报错拒绝），予以否决。

## 7. 无权限绝对路径的系统授权提示触发方式

- **Decision**：尝试直接对目标目录执行一次 `FileManager` 读操作（如 `contentsOfDirectory`）；若因权限被拒绝（`NSFileReadNoPermissionError` 或等价错误码），且目标路径落在 macOS 已知受 TCC（Transparency, Consent, and Control）保护的用户目录集合内（如 `~/Desktop`、`~/Documents`、`~/Downloads` 等——这类目录即使应用不再被 App Sandbox 限制，仍受独立的 TCC 隐私授权机制约束），系统会在**首次访问时由 macOS 自动弹出授权提示**（这是 TCC 的内建行为，无需应用显式调用弹窗 API）；应用侧只需正常发起文件访问请求即可触发，无需集成 `NSOpenPanel` 变通方案。若访问失败但不属于 TCC 首次询问场景（如真正的磁盘权限不足、路径不存在等），按 FR-013 后半段在内容区域显示错误信息。
- **Rationale**：TCC 弹窗是 macOS 系统对首次访问受保护目录的内建行为，触发条件是"应用发起访问且未被拒绝过"，不依赖应用是否处于 App Sandbox；此调研确认 FR-013「尝试触发 macOS 系统级授权申请提示」在无沙盒模式下的可行落地方式就是"正常发起文件访问"，不需要额外的 API 调用。
- **Alternatives considered**：
  - 使用 `NSOpenPanel` 强制用户重新选择目录以换取书签授权（沙盒模式下的常规做法，如现有 `openFolder()`）——与"位置"收藏流程语义不同（地址栏跳转到未收藏目录不需要用户走完整的收藏流程），且无沙盒模式下 `NSOpenPanel` 并非触发 TCC 提示的必要手段，予以否决。

## 8. 现有测试基线

- **Decision**：`macos/kepler` 当前无 XCTest target，本特性不新增测试基础设施；`/speckit-tasks` 阶段的验证任务以 [quickstart.md](./quickstart.md) 描述的手动验证场景为准。
- **Rationale**：与宪章原则 V「不得修改与本需求无必要关系的既有模块」一致——引入全新测试 target/框架超出 FR-001–FR-020 的字面范围，且未见用户显式要求；若后续需要自动化测试基础设施，应作为独立特性单独授权。
- **Alternatives considered**：N/A（现状确认，非技术选型）。
