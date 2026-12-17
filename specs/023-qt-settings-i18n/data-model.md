# 数据模型（Phase 1）：MTProxima 独立设置页面与中英文双语支持（含 MTPdf 同步）

**Feature**: `023-qt-settings-i18n` | **Date**: 2026-12-17 | **Spec**: [spec.md](./spec.md)

本特性不引入数据库表，偏好通过跨平台轻量 INI 配置文件持久化，界面导航状态为内存运行时模型。

---

## 1. 核心实体

### 1.1 `LanguagePreference`（语言偏好状态）

描述用户选择的语言模式与经系统环境解析后实际生效的界面语言。

| 字段 | 类型 | 说明 | 约束 / 校验规则 |
| :--- | :--- | :--- | :--- |
| `languageMode` | `QString` | 用户选择的语言模式 | 合法值：`"system"`（默认）、`"zh_CN"`、`"en_US"`；任何其他非法值均回退为 `"system"` |
| `effectiveLanguage` | `QString` | 当前实际生效的界面语言 | 只读；取值：`"zh_CN"` \| `"en_US"` |

**解析规则（`resolveEffectiveLanguage(mode)`）**：
- `mode == "zh_CN"` → `"zh_CN"`
- `mode == "en_US"` → `"en_US"`
- `mode == "system"`（含缺省或非法值回退）：
  - 检查 `QLocale::system().language() == QLocale::Chinese`（或 `uiLanguages()` 首选属中文）：命中则 `"zh_CN"`，否则回退为 `"en_US"`。

---

### 1.2 `SharedSettingsStore`（跨进程共享配置存储）

由 `MTProxima` 写入、同时被 `MTProxima` 与 `MTPdf` 共同读取与监听的 INI 配置文件。

| 属性 | 定义 |
| :--- | :--- |
| 存储格式 | `QSettings::IniFormat`，`QSettings::UserScope` |
| 组织 / 应用标识 | Organization = `"huable"`，Application = `"Proxima"` |
| 键路径 | `General/language` |
| 默认值（键缺失或不可读） | `"system"` |
| 合法写入值 | `"system"` \| `"zh_CN"` \| `"en_US"` |

**容错规则**：
- 若配置文件不存在、内容为空、无法解析或包含非预期字符串（如 `"fr_FR"`、`123`），读取逻辑不报错不崩溃，按 `"system"` 处理。

---

### 1.3 `SettingsNavigationState`（设置页导航状态）

描述 `App.qml` 中文件主界面与独立设置页之间的无损切换状态。

| 字段 | 类型 | 说明 | 约束 / 校验规则 |
| :--- | :--- | :--- | :--- |
| `settingsActive` | `bool` | 当前是否处于独立设置页 | 默认 `false`；进入设置页置 `true`，点击“返回”置 `false` |
| `filesPageAlive` | `FilesPage` 实例 | 常驻存活的文件管理主界面 | `settingsActive == true` 时仅隐藏（`visible: false`）而不销毁，确保所有标签页与 `NavigationSession` 历史完整保留 |
