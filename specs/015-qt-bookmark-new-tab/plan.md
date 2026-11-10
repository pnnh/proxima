# Implementation Plan: 收藏新标签打开

**Date**: 2026-11-10  
**Spec**: [spec.md](./spec.md)  
**Status**: Constitution Check PASSED

## Summary

侧栏书签右键菜单：「打开」「在新标签打开」；后者 `createTab(true)` + `submitAddress(url)`。无新窗口。

## Technical Context

QML Menu + 既有 `createTab` / `NavigationSession.submitAddress`。

## Constitution Check

| I–VI | ✅ |

## Project Structure

`FilesPage.qml` 侧栏 delegate 增加 ContextMenu。
