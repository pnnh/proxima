# Implementation Plan: 016 情境命令条壳层

**Date**: 2026-11-10
**Spec**: [spec.md](./spec.md)
**Status**: Constitution Check PASSED

## Summary

在 FilesPage 地址栏与 errorBar/内容区之间插入 ContextualCommandBar；按 showingWeb / localMode 选择 profile；无匹配则 height=0。

## Technical Context

QML；无新持久化。

## Constitution Check

| I–VI | ✅ 仅壳与占位 |

## Project Structure

```
content/pages/files/ContextualCommandBar.qml
FilesPage.qml  # 接入与锚点
```
