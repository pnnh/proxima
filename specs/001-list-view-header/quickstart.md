# Quickstart Validation: List View Header

## Prerequisites

- Windows 10/11 x64 with SDK 10.0.26100.0+
- .NET 10.0 SDK installed
- Visual Studio 2022+ with WinUI 3 workload
- Project builds successfully (`dotnet build` or VS build)

## Build & Run

```bash
# From repo root, build the solution
dotnet build windows/CsWinRTApp/CsWinRTApp.csproj -c Debug
```

Or open the solution in Visual Studio and press F5.

## Validation Scenarios

### V-001: Header Appears in List View

1. Launch the app
2. Click "选择目录" and pick a folder with files
3. Click the "列表视图" button (list icon) in the toolbar
4. **Expected**: A header row appears at the top showing "名称", "修改时间", "类型"
5. Click the "网格视图" button (grid icon)
6. **Expected**: Header row disappears
7. Switch back to list view
8. **Expected**: Header row reappears

### V-002: Column Data Alignment

1. In list view with files loaded
2. **Expected**: Each file's name, modification time, and type text aligns under its corresponding header label
3. Verify modification times show realistic dates (not all zeros or placeholders)

### V-003: Header Sticky During Scroll

1. Open a folder with 50+ files in list view
2. Scroll down through the list
3. **Expected**: Header row stays fixed at top; list items scroll beneath it

### V-004: Column Resize by Drag

1. In list view, hover the mouse over the divider between "名称" and "修改时间" headers
2. **Expected**: Cursor changes to horizontal resize (↔)
3. Click and drag the divider to the right
4. **Expected**: Name column grows, Modification Time column shrinks, data re-aligns in real time
5. Release the mouse
6. **Expected**: Columns stay at new widths

### V-005: Minimum Column Width

1. Drag a column divider to make a column as narrow as possible
2. **Expected**: Column stops shrinking at minimum width (~50px), never collapses to zero

### V-006: Double-Click Auto-Fit

1. In list view with files of varying name lengths
2. Double-click the divider between "名称" and "修改时间"
3. **Expected**: Name column auto-fits to the widest file name visible

### V-007: Empty List

1. Open an empty folder in list view
2. **Expected**: Header row is visible with all three column labels, even with no items below

### V-008: Width Reset on Restart

1. Resize columns to non-default widths
2. Close and reopen the application
3. Navigate to the same folder in list view
4. **Expected**: Column widths are back to their defaults
