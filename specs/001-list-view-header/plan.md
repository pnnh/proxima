# Implementation Plan: List View Header

**Branch**: `001-list-view-header` | **Date**: 2026-06-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/001-list-view-header/spec.md`

## Summary

Add a column header row (Name, Modification Time, Type) to MainPage's list view in CsWinRTApp, with drag-to-resize and double-click auto-fit, following Windows Explorer's detail view conventions. The header remains sticky during scroll and resets column widths on app restart.

## Technical Context

**Language/Version**: C# / .NET 10.0

**Primary Dependencies**: WinUI 3 (Windows App SDK 2.1.3), CsWinRT 2.2.0

**Storage**: SQLite (folder history only — no column width persistence needed)

**Testing**: Manual testing (no automated test project in current codebase)

**Target Platform**: Windows 10/11 x64, minimum SDK 10.0.26100.0

**Project Type**: Desktop app (WinExe with MSIX packaging)

**Performance Goals**: Column resize must update at 60fps with no perceptible lag

**Constraints**: Header must use WinUI 3 XAML controls and match native Windows visual conventions

**Scale/Scope**: Single page change (MainPage), 2 files modified (XAML + code-behind), 1 model extended

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Constitution file is a template placeholder — no project-specific gates defined. Gate passes by default.

## Project Structure

### Documentation (this feature)

```text
specs/001-list-view-header/
├── plan.md              # This file
├── research.md          # Phase 0 output
├── data-model.md        # Phase 1 output
├── quickstart.md        # Phase 1 output
└── tasks.md             # Phase 2 output (NOT created by /speckit-plan)
```

### Source Code (repository root)

```text
windows/CsWinRTApp/
├── CsWinRTApp.csproj
├── Pages/
│   └── MainPage.xaml          # Add header row to list view area
│   └── MainPage.xaml.cs       # Add resize/auto-fit pointer event handlers
├── Models/
│   └── GeFileInfo.cs          # Add LastModified property
│   └── GeFileView.cs          # Expose LastModified from GeFileInfo
└── Services/
    └── FileService.cs         # Populate LastModified when loading files
```

**Structure Decision**: Single existing project — all changes within `windows/CsWinRTApp/`. No new projects or directories needed.
