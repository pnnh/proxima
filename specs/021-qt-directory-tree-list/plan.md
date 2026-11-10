# Implementation Plan: Qt 目录树形列表与分栏表头

**Branch**: `021-qt-directory-tree-list` | **Date**: 2026-11-10 | **Spec**: [spec.md](./spec.md)

## Summary

扩展 `FileViewModel` 为可懒加载展开的扁平行树，暴露名称/类型/修改时间/大小等角色；重做 `FilesDetail.qml`：钉住表头、可拖列宽、横向滚动、目录三角仅点展开、单击选中、双击导航（文件仍预览）。不做表头排序。

## Technical Context

**Language/Version**: C++23 + QML（Qt 6）  
**Primary Dependencies**: `QAbstractListModel`、`QFileInfo`、既有 quark `selectFilesVector`  
**Storage**: N/A  
**Testing**: quickstart 手工 + macos 构建  
**Target Platform**: Qt Files 壳  
**Project Type**: desktop-app  
**Constraints**: 仅三角展开；无排序；列宽会话内保持  
**Scale/Scope**: `file.h`/`file.cpp` + `FilesDetail.qml`

## Constitution Check

| I–VI | ✅ 澄清已锁定；不新增排序/单击展开 |

**阶段报告**：Assumption=懒加载直接子级+QFileInfo 补大小；默认值=列最小宽内部常量；超出=无；触碰=file.*、FilesDetail.qml；委派=用户「继续」批准 plan→impl。

## Project Structure

```text
linux/proxima/content/sources/file.h
linux/proxima/content/sources/file.cpp
linux/proxima/content/pages/files/FilesDetail.qml
specs/021-qt-directory-tree-list/*
```

## Complexity Tracking

无。
