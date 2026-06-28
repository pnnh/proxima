# Data Model: File Context Menu

## No New Entities

This feature does not introduce new persistent entities. It operates on existing `GeFileView` / `GeFileInfo` objects.

## UI State (code-behind, not persisted)

### Context Menu State

| Field | Type | Description |
|-------|------|-------------|
| _contextMenuTargetItem | GeFileView? | The file/directory item that was right-clicked, set before showing the context menu flyout |

### MenuFlyout Structure

| Menu Item | Label | Icon Glyph | Action |
|-----------|-------|------------|--------|
| DeleteMenuItem | "删除" |  (Delete) | Show confirmation dialog, then move to Recycle Bin |

## Existing Entities Used

### GeFileView (unchanged)

- `FileInfo.FilePath` — used to identify the file/directory to delete
- `FileInfo.IsDirectory` — used to choose between file delete and directory delete methods

### FilesCollection (ObservableCollection\<GeFileView\>, unchanged)

- Items removed from this collection after successful delete — triggers automatic UI update in both GridView and ListView
