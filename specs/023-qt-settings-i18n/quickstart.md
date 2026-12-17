# 端到端验证指南（Phase 1）：MTProxima 独立设置页面与中英文双语支持（含 MTPdf 同步）

**Feature**: `023-qt-settings-i18n` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

---

## 1. 前置条件与构建验证

1. 本机 Qt 6 SDK 已安装 `Qt6::LinguistTools`（当前 macOS Qt 6.12.0 已具备）。
2. 执行配置与双目标构建：

```bash
cmake --preset macos
cmake --build /Users/Larry/Projects/PROXIMA/proxima/build/macos --config Debug --target MTProxima MTPdf
```

**预期结果**：
- CMake 成功编译 `proxima_en_US.ts` 为 `.qm` 并嵌入 `MTI18n` 资源。
- `MTProxima` 与 `MTPdf` 均编译链接成功。

---

## 2. 核心场景验收

### 场景 A：齿轮入口进入设置页与无损返回（US1 / SC-001）
1. 启动 `MTProxima`，打开 2 个以上标签页并分别导航至不同目录或预览文件。
2. 点击主窗口最上方标签栏最右侧的齿轮设置图标。
3. **验证**：主窗口全窗口切换为设置页面，顶部显示返回按钮与“设置”标题。
4. 点击设置页顶部“返回”按钮。
5. **验证**：回到主文件管理界面，原有的全部标签页、当前激活标签及前进/后退历史均完整保留。

### 场景 B：首次启动默认 `跟随系统` 与回退规则（US2 / SC-002）
1. 清理既有测试配置文件（如删除 `~/.config/huable/Proxima.ini`），启动 `MTProxima`。
2. **验证**：
   - 在中文操作系统下，主窗口标题为 `希波万象`，界面显示简体中文，设置页下拉框选中 `跟随系统`。
   - 若以英文系统语言（如 `LANG=en_US.UTF-8` 或系统设为 English/日文）启动，界面显示英文，主窗口标题为 `HUABLE`，设置页下拉框选中 `Follow System`。

### 场景 C：语言热切换、持久化与翻译覆盖（US2 / SC-003、SC-004）
1. 在设置页将语言切换为 `English`。
2. **验证**：无需重启，设置页自身文案、返回按钮与主窗口标题（变为 `HUABLE`）在 1 秒内立即更新为英文；下拉框仍显示 `"简体中文"` 与 `"English"` 母语选项。
3. 点击“Back”返回主界面，检查标签栏、侧边栏、地址栏提示、上下文工具栏、文件详情表头及内嵌 PDF 预览工具栏。
4. **验证**：全部界面可见文案均为英文；在地址栏输入不存在路径，确认 C++ 错误提示条以英文显示。
5. 重启 `MTProxima`，验证仍保持英文界面与 `English` 选中项；切回 `简体中文` 验证即时恢复中文与标题 `希波万象`。

### 场景 D：独立 `MTPdf` 跟随与同步更新（US3 / SC-005）
1. 先启动独立 `MTPdf`（无参空状态窗口或打开任意 PDF）。
2. 在 `MTProxima` 设置页将语言切换为 `English`。
3. **验证**：已打开的 `MTPdf` 窗口同步刷新为英文（工具栏 `Zoom Out` / `Zoom In`、空状态提示文案等）；若关闭并重新打开 `MTPdf`，仍保持英文。
4. 在 `MTProxima` 切回 `简体中文`，验证 `MTPdf` 同步恢复中文。
