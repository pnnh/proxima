# Research: File Context Menu

## R-001: Context Menu Implementation in WinUI 3

**Decision**: Use `MenuFlyout` defined as a page-level resource, shown programmatically via `RightTapped` event on item containers. Store the right-clicked `GeFileView` item in a field before showing the flyout, so the menu item click handler knows which file to operate on.

**Rationale**: WinUI 3's `MenuFlyout` is the native context menu control. Defining it as a resource (not inline per item template) avoids creating one flyout per item in virtualized lists. The `RightTapped` event fires on right-click and long-press (touch), covering all input modalities. `ContextFlyout` on the template root would also work but requires the item to be data-bound, which is harder with `ContainerContentChanging` virtualization.

**Alternatives considered**:
- `ContextFlyout` property on each item — creates per-item flyout instances in virtualized lists, wasteful
- Handling at the ListView/GridView level — harder to identify which item was right-clicked
- `CommandBarFlyout` — overkill for a simple menu, designed for command bars

## R-002: Recycle Bin Integration

**Decision**: Use `Microsoft.VisualBasic.FileIO.FileSystem.DeleteFile` with `RecycleOption.SendToRecycleBin` for files, and `FileSystem.DeleteDirectory` with `RecycleOption.SendToRecycleBin` for directories.

**Rationale**: This is the simplest, most reliable .NET approach for Recycle Bin operations. The `Microsoft.VisualBasic` assembly is included in the .NET runtime — no additional NuGet packages needed. It handles all the Windows Shell integration internally, including proper Recycle Bin metadata so files can be restored.

**Alternatives considered**:
- P/Invoke `SHFileOperationW` — requires manual struct marshalling, more error-prone
- `IFileOperation` COM interface — complex COM interop for a simple operation
- `StorageFile.DeleteAsync(StorageDeleteOption.Default)` — requires async StorageFile acquisition, overly complex for local files already referenced by path

## R-003: Confirmation Dialog

**Decision**: Use WinUI 3 `ContentDialog` with Primary/Close buttons. Set `XamlRoot` to the current page's `XamlRoot` (required in WinUI 3). Show the file/directory name in the dialog content.

**Rationale**: `ContentDialog` is the standard WinUI 3 modal dialog. It blocks interaction until dismissed, preventing accidental operations. Using `ContentDialogResult.Primary` for confirm and `ContentDialogResult.None`/Close for cancel follows WinUI conventions.

**Alternatives considered**:
- `MessageDialog` — deprecated in WinUI 3
- Windows.UI.Popups — not available in WinUI 3 desktop
- Custom flyout — non-standard, users expect a modal dialog for destructive actions

## R-004: Grid View Item Right-Click Targeting

**Decision**: Handle `RightTapped` on the `Border` element (`FileContainer`) in the GridView item template. The `Border.Tag` is already set to the `GeFileView` item in the `LoadFile` method — reuse this to identify the right-clicked item.

**Rationale**: The GridView item template uses a `Border` as root, and `LoadFile` already sets `ctrBorder.Tag = item`. This Tag contains the `GeFileView` reference, making it straightforward to retrieve the item on right-click.

## R-005: List View Item Right-Click Targeting

**Decision**: Handle `RightTapped` on the outer `Grid` in the ListView item template. Set `DataContext` or use `FileListView.SelectedItem` after programmatic selection to identify the item.

**Rationale**: The ListView item template's root Grid doesn't currently carry the item reference in Tag (unlike GridView). The simplest approach is to handle `RightTapped` at the ListView level and use the selected item, or to find the item from `args.OriginalSource` by walking the visual tree to the `ListViewItem` container.

## R-006: View Refresh After Delete

**Decision**: Remove the deleted `GeFileView` from `FilesCollection` (the `ObservableCollection`) after successful Recycle Bin operation. The `ObservableCollection` automatically notifies both GridView and ListView to update.

**Rationale**: Removing from the bound collection is the most efficient approach — no need to reload the entire directory. The view updates instantly via data binding. Update the status bar text to reflect the deletion.
