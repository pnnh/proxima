# Implementation Plan: File Context Menu

**Branch**: `002-file-context-menu` | **Date**: 2026-06-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/002-file-context-menu/spec.md`

## Summary

Add right-click context menu to file/directory items in both grid view and list view on MainPage. The menu includes a "Delete" action that moves items to the Windows Recycle Bin with confirmation dialog and error handling.

## Technical Context

**Language/Version**: C# / .NET 10.0

**Primary Dependencies**: WinUI 3 (Windows App SDK 2.1.3), Microsoft.VisualBasic.FileIO (for Recycle Bin integration)

**Storage**: N/A (no persistence needed)

**Testing**: Manual testing (no automated test project)

**Target Platform**: Windows 10/11 x64, minimum SDK 10.0.26100.0

**Project Type**: Desktop app (WinExe with MSIX packaging)

**Performance Goals**: Context menu appears instantly (<100ms)

**Constraints**: Must use Recycle Bin (not permanent delete); single-item operations only

**Scale/Scope**: Single page change (MainPage), 2 files modified (XAML + code-behind), 1 service extended

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Constitution file is a template placeholder — no project-specific gates defined. Gate passes by default.

## Project Structure

### Documentation (this feature)

```text
specs/002-file-context-menu/
├── plan.md              # This file
├── research.md          # Phase 0 output
├── data-model.md        # Phase 1 output
├── quickstart.md        # Phase 1 output
└── tasks.md             # Phase 2 output (NOT created by /speckit-plan)
```

### Source Code (repository root)

```text
windows/CsWinRTApp/
├── Pages/
│   └── MainPage.xaml          # Add MenuFlyout resource and RightTapped event wiring
│   └── MainPage.xaml.cs       # Context menu show logic, delete confirmation, error handling
└── Services/
    └── FileService.cs         # Add MoveToRecycleBin method
```

**Structure Decision**: Single existing project — all changes within `windows/CsWinRTApp/`. FileService is extended with a delete method; no new files needed.
