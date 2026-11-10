# Implementation Plan: Qt 打开目标与本地文件预览

**Branch**: `012-qt-open-target-preview`（git 分支名可与目录独立）  
**Date**: 2026-11-09  
**Spec**: [spec.md](./spec.md)  
**Status**: Constitution Check PASSED；Phase 0/1 已执行

## Summary

在 009–011 之上扩展本地导航：地址栏左侧「打开」单选文件/目录 → 规范为本地 URL → 与 `submitAddress` 同一管道。本地目标按类型分流为目录列表 / 文本只读 / 常见图片适应窗口 / 其它文件元数据。移除原「+ → locations」入口。收藏夹留待 013+。

## Technical Context

**Language/Version**: C++23 + QML  
**Primary Dependencies**: 既有 Qt6 Quick / Dialogs（FolderDialog 或 FileDialog）；可选沿用 WebEngine（011，本切片不改开关语义）  
**Storage**: 无新增持久化；停止经「+」写入 `locations`  
**Testing**: [quickstart.md](./quickstart.md) 手工；路径规范化可加 quark/proxima 单测（若改 ResolvePath）  
**Target Platform**: Linux 第一方；Windows 盘符/`file://` 按契约验证；macOS 本地打开主路径  
**Constraints**: FR-014 禁止收藏/星标/侧栏重定义/新窗口/可编辑文本/全功能看图  
**Scale/Scope**: `NavigationSession` 本地模式扩展 + FilesPage 地址栏左侧打开 + 内容区预览切换 + 移除旧「+」

## Constitution Check

| 原则 | 结果 |
| --- | --- |
| I | ✅ 仅 FR-001–FR-015；收藏明确排除 |
| II | ✅ 文本/图片白名单与截断策略来自用户锁定伞形澄清 + spec Assumptions；非 Agent 擅自产品决策 |
| III–V | ✅ 最小扩展既有会话与 FilesPage；不预做收藏夹 |
| VI | ✅ 成功标准可手工验证 |

**PASSED**（Post-Design 复核同）

## Project Structure

```text
specs/012-qt-open-target-preview/
├── plan.md / research.md / data-model.md / quickstart.md
├── contracts/local-target-preview-contract.md
└── tasks.md

linux/proxima/
├── content/sources/navigation_session.*   # 文件目标校验 + localMode
├── content/pages/files/FilesPage.qml      # 打开按钮、移除旧 +、内容切换
├── content/pages/files/TextPreviewPane.qml / ImagePreviewPane.qml / FileInfoPane.qml  # 或等价内联
└── （可选）quark ResolvePath 修复 + 单测
```

## Complexity Tracking

无违规项。
