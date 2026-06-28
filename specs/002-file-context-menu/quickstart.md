# Quickstart Validation: File Context Menu

## Prerequisites

- Windows 10/11 x64 with SDK 10.0.26100.0+
- .NET 10.0 SDK installed
- Visual Studio 2022+ with WinUI 3 workload
- Project builds successfully
- A test folder with expendable files (that can be safely moved to Recycle Bin)

## Build & Run

```bash
# From repo root, build with MSBuild (required for C++ dependency)
msbuild windows/CsWinRTApp/CsWinRTApp.csproj /t:Build /p:Configuration=Debug /p:Platform=x64
```

Or open the solution in Visual Studio and press F5.

## Validation Scenarios

### V-001: Context Menu in Grid View

1. Launch the app and open a folder with files
2. Ensure grid view is active (default)
3. Right-click on a file item
4. **Expected**: A context menu appears at the cursor with a "删除" menu item
5. Press Escape
6. **Expected**: Menu closes

### V-002: Context Menu in List View

1. Switch to list view (click list icon in toolbar)
2. Right-click on a file item
3. **Expected**: A context menu appears at the cursor with a "删除" menu item
4. Click elsewhere
5. **Expected**: Menu closes

### V-003: Context Menu on Directory

1. In either view, right-click on a directory item
2. **Expected**: Same context menu appears with "删除" option

### V-004: Delete File to Recycle Bin

1. Right-click a test file and select "删除"
2. **Expected**: A confirmation dialog appears showing the file name
3. Click confirm
4. **Expected**: File disappears from the view, status bar updates
5. Open Windows Recycle Bin
6. **Expected**: The deleted file is in the Recycle Bin and can be restored

### V-005: Delete Directory to Recycle Bin

1. Right-click a test directory and select "删除"
2. Confirm the deletion
3. **Expected**: Directory disappears from the view
4. Check Recycle Bin — directory and contents should be recoverable

### V-006: Cancel Delete

1. Right-click a file and select "删除"
2. **Expected**: Confirmation dialog appears
3. Click cancel
4. **Expected**: File remains in the view, unchanged

### V-007: Delete Failure (Read-Only File)

1. Create a read-only file in the test folder (`attrib +r testfile.txt`)
2. Right-click it and select "删除", confirm
3. **Expected**: An error message is shown explaining the failure
4. **Expected**: File remains in the view

### V-008: Empty Area Right-Click

1. Right-click on empty space in the file view (not on any item)
2. **Expected**: No context menu appears
