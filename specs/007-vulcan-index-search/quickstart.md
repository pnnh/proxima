# Quickstart: 位置目录索引与关键词搜索 验证指南

**Feature**: [spec.md](./spec.md) | **Plan**: [plan.md](./plan.md) | **Data Model**: [data-model.md](./data-model.md) | **Contract**: [contracts/vulcan.proto](./contracts/vulcan.proto)

vulcan 与 Kepler 均无自动化测试基础设施（见 `research.md`），本指南是本特性的主要交付验证方式。

## 前置条件

1. **系统权限**：为 `vulcan_server` 可执行文件手动授予「完全磁盘访问权限」——系统设置 → 隐私与安全性 → 完全磁盘访问权限 → 添加构建产物路径下的 `vulcan_server`（spec.md FR-001，已澄清为操作前提，不由 Kepler 引导）。
2. 已按仓库根 `AGENTS.md`/`CLAUDE.md` 完成一次 `MTGravity` 与 vulcan 相关 vcpkg 依赖的安装（`unofficial-sqlite3` 是本特性新增依赖，随 `cmake --preset` 首次配置自动拉取）。
3. 准备至少一个包含数十个文件/若干子目录的测试目录，作为 Kepler 「位置」列表中的测试位置。

## 构建 vulcan（新增索引/搜索能力）

```bash
cmake --preset macos   # 首次或依赖变更后需要重新 configure，拉取 unofficial-sqlite3
cmake --build --preset macos --target vulcan_server
VULCAN_PORT=50052 ./build/macos/services/vulcan/vulcan_server   # 实际产物路径以 cmake --build 输出为准
```

验证：日志应输出 `vulcan gRPC server listening on 127.0.0.1:50052`，无 sqlite/依赖相关的启动错误。

## 构建 Kepler（新增 VulcanGRPCClient 与 UI）

```bash
cd macos/kepler
xcodebuild -project Kepler.xcodeproj -scheme Kepler -configuration Debug -destination 'platform=macOS' build
```

验证：`BUILD SUCCEEDED`，日志中无 `error:`。

## 验证场景（对应 spec.md 各 User Story）

### 场景 A — 位置目录建立/更新索引 + 加载指示（User Story 1）

1. 启动 vulcan_server，运行 Kepler，通过侧边栏「+」添加测试目录为「位置」。
2. 点击该位置条目，观察其最右侧短暂出现系统原生加载指示图标，随后消失。
3. 核对测试目录下出现 `.vulcan/index.sqlite`。
4. 索引期间正常浏览该目录（打开文件、切换子文件夹），确认无卡顿。
5. 再次点击同一位置条目，确认表现为「更新」而非从零重建（可通过 vulcan 日志或 `indexed_file_count` 观察）。
6. 停止 vulcan_server，点击一个位置条目，确认浏览不受影响，仅索引请求本身失败。

### 场景 B — 关键词搜索（User Story 2）

1. 确保场景 A 中的位置已完成索引。
2. 点击工具栏最右侧按钮组最左侧的搜索图标，确认原地展开为输入框，**同时新建文件夹/新建文件/排序/隐藏文件/网格列表切换等其它按钮仍然可见**（不再因搜索展开而整体消失；2026-09-04 增量修复项）。
3. 输入一个已知文件名关键词的大小写混合形式（如实际文件为 `IMG_0001.png`，输入 `img`），确认结果中包含该文件。
4. 导航到位置目录下的某个子目录后再次搜索，确认结果被限定在该子目录范围内。
5. 清空关键词或退出搜索状态，确认内容区域恢复为正常浏览视图。
6. **（2026-09-04 增量）** 搜索框有内容时，聚焦搜索框按 ESC：确认关键词被清空、搜索框收起、工具栏恢复原按钮排列。
7. **（2026-09-04 增量）** 再次展开搜索框并输入关键词，确认搜索框右侧出现 clear 图标；点击该图标：确认关键词清空且搜索框收起（而不是仅清空关键词）。
8. **（2026-09-04 增量）** 展开搜索框但保持关键词为空，点击工具栏中间的标题文字区域：确认搜索框收起、恢复原按钮排列。
9. **（2026-09-04 增量）** 展开搜索框并输入关键词后，点击工具栏中间的标题文字区域：确认搜索框**不**收起、关键词**不**被清空（避免误清空）。
10. **（2026-09-04 增量）** 缩小窗口宽度直至工具栏放不下全部按钮：确认多出的图标被收进系统原生的 "»" 溢出菜单，且菜单内的图标点击仍然可用，而不是整体消失或布局错乱。

### 场景 C — 搜索结果排序（User Story 3）

1. 在场景 B 的搜索结果（列表视图）下，依次点击「名称/大小/修改时间/类型」表头。
2. 核对排序效果、加粗+箭头样式与浏览普通目录列表时一致（复用 Feature 006 组件，行为应完全一致）。
3. 切换到网格视图查看同一搜索结果，确认不显示表头，网格渲染正常。

### 场景 D — 搜索状态与结果边界提示（User Story 4）

1. 构造一个匹配结果超过 200 条的关键词（例如测试目录下批量生成同前缀文件），确认结果列表下方出现「结果过多，请优化关键词」提示，且展示数量不超过 200。
2. 对一个刚触发索引、尚未完成的位置立即发起搜索，确认提示为「索引未完成，请稍后重试」而非「无结果」。
3. 输入一个搜索请求发出到响应之间，确认搜索框最右侧短暂显示加载指示图标。

### 场景 E — 位置右键菜单：移除位置与手动刷新索引（User Story 5）

1. 在侧边栏「位置」条目上单击右键，确认菜单包含「移除位置」与「刷新位置索引」。
2. 点击「刷新位置索引」，确认触发一次索引请求（观察加载指示图标出现/消失，及 vulcan 日志）。
3. 索引请求进行中时再次点击「刷新位置索引」，确认未产生第二次请求（vulcan 日志中不应出现重复的并发 `UpdateIndex` 调用）。
4. 点击「移除位置」，确认该条目从侧边栏消失，且 `.vulcan/index.sqlite` 仍保留在测试目录下（未被删除）。

### 场景 F — vulcan 服务异常时的错误提示（User Story 6）

1. 停止 vulcan_server，在 Kepler 中发起搜索，确认内容区域显示简短错误信息与错误码，搜索框加载指示图标消失。
2. 重新启动 vulcan_server 后，构造一次会返回业务错误的调用（如对只读目录发起索引/搜索，验证 `ERROR_CODE_LOCATION_READONLY` 对应提示「该位置不支持搜索（只读）」）。

## 验收通过标准

场景 A–F 的核对点全部符合预期，且 `cmake --build` 与 `xcodebuild build` 均无错误，视为本特性交付验证通过。
