# Implementation Plan: Qt 文件壳嵌入式网页浏览

**Branch**: `011-qt-webengine-browse`（当前 git 为 `main`）  
**Date**: 2026-11-09  
**Spec**: [spec.md](./spec.md)  
**Status**: Constitution Check PASSED；Phase 0/1 已执行

## Summary

在 009/010 之上为活动标签增加 `http`/`https` 嵌入浏览：扩展 `NavigationSession` 统一历史（file|web）；启用时用 Qt WebEngine Quick 渲染；CMake `PROXIMA_ENABLE_WEBENGINE` 门控，关闭时本地壳仍可构建运行。

## Technical Context

**Language/Version**: C++23 + QML  
**Primary Dependencies**: 既有 Qt6 Quick；可选 `Qt6::WebEngineQuick`  
**Storage**: 无新增持久化  
**Testing**: quickstart 手工；构建开关开/关各编一次  
**Target Platform**: Linux 第一方启用 WebEngine；其它环境可关闭  
**Constraints**: FR-009 禁止书签/下载器/证书页/扩展/远程 FS  
**Scale/Scope**: FilesPage 内容区切换 + NavigationSession 历史扩展 + CMake/main 初始化

## Constitution Check

| 原则 | 结果 |
| --- | --- |
| I | ✅ 仅 FR-001–FR-011 |
| II | ✅ 开关默认与探测降级属构建内部细节（Assumptions 已授权自动降级） |
| III–V | ✅ 最小改动；不预做完整浏览器 |
| VI | N/A |

**PASSED**（Post-Design 复核同）

## Project Structure

```text
specs/011-qt-webengine-browse/
├── plan.md / research.md / data-model.md / quickstart.md
├── contracts/web-navigation-contract.md
└── tasks.md

linux/proxima/
├── CMakeLists.txt          # PROXIMA_ENABLE_WEBENGINE
├── main.cpp                # WebEngine initialize（启用时）
├── content/sources/navigation_session.*  # contentKind + web 历史
├── content/pages/files/FilesPage.qml     # 文件/网页视图切换
└── content/pages/files/WebPane.qml       # 仅启用时加入模块
```

## Complexity Tracking

无违规项。
