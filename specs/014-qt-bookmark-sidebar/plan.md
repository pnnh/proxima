# Implementation Plan: Qt 侧栏收藏夹增强

**Branch**: `014-qt-bookmark-sidebar`  
**Date**: 2026-11-10  
**Spec**: [spec.md](./spec.md)  
**Status**: Constitution Check PASSED

## Summary

在 013 侧栏书签列表上增加：三态图标（web 可试 favicon）、URL 裁剪+tooltip、行内取消收藏、搜索过滤。

## Technical Context

**Language/Version**: C++23 + QML  
**Primary Dependencies**: 既有 BookmarkViewModel；Qt Quick Controls  
**Storage**: 无新表；过滤为内存过滤  
**Testing**: quickstart 手工  
**Constraints**: FR-007 禁止新标签/新窗口  

## Constitution Check

| 原则 | 结果 |
| --- | --- |
| I–VI | ✅ 仅 FR-001–007；favicon 失败回退属 Assumptions |

**PASSED**

## Project Structure

```text
FilesPage.qml          # 侧栏搜索、delegate 图标/tooltip/取消
bookmark.h/.cpp        # filterQuery、removeBookmark
```

## Complexity Tracking

无违规项。
