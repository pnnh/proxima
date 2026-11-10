# Implementation Plan: Qt 书签模型与地址栏收藏

**Branch**: `013-qt-bookmark-model`  
**Date**: 2026-11-10  
**Spec**: [spec.md](./spec.md)  
**Status**: Constitution Check PASSED；Phase 0/1 已执行

## Summary

用持久化书签（url + kind）替换侧栏旧 `locations` 语义；地址栏右侧星标切换当前地址收藏状态；侧栏列出书签并点击在活动标签打开。旧表**清空重建**为 `bookmarks`。

## Technical Context

**Language/Version**: C++23 + QML  
**Primary Dependencies**: 既有 Qt6 Quick；SQLite（沿用 LocationService 所用库路径模式）  
**Storage**: SQLite `bookmarks` 表；废弃向 `locations` 写入  
**Testing**: [quickstart.md](./quickstart.md) 手工  
**Target Platform**: Linux 第一方；macOS/Windows 同壳验证  
**Constraints**: FR-010 禁止新窗口/搜索 UI/favicon/重命名等  
**Scale/Scope**: BookmarkService + ViewModel；FilesPage 星标与侧栏改绑；可选瘦身 LocationService

## Constitution Check

| 原则 | 结果 |
| --- | --- |
| I | ✅ 仅 FR-001–FR-011 |
| II | ✅ 清空重建来自用户锁定伞形 §7.4 |
| III–V | ✅ 最小替换侧栏数据源 + 星标 |
| VI | ✅ quickstart 可验 |

**PASSED**

## Project Structure

```text
specs/013-qt-bookmark-model/
├── plan.md / research.md / data-model.md / quickstart.md
├── contracts/bookmark-contract.md
└── tasks.md

linux/proxima/
├── services/bookmark_service.*     # 或扩展 location_service → bookmarks
├── content/sources/bookmark*.*     # ViewModel
└── content/pages/files/FilesPage.qml  # 星标 + 侧栏绑定
```

## Complexity Tracking

无违规项。
