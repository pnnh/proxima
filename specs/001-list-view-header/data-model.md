# Data Model: List View Header

## Modified Entities

### GeFileInfo (existing — extended)

| Field | Type | New? | Description |
|-------|------|------|-------------|
| FilePath | string | no | Full path to file or directory |
| IsDirectory | bool | no | Whether this entry is a directory |
| IsWebpPending | bool | no | WebP conversion in progress |
| IsSvgPending | bool | no | SVG rendering in progress |
| ThumbnailPath | string | no | Path to converted thumbnail |
| **LastModified** | **DateTime** | **yes** | Last write time of file/directory, populated from filesystem |

**Validation**: `LastModified` defaults to `DateTime.MinValue` if filesystem metadata is inaccessible.

### GeFileView (existing — extended)

| Field | Type | New? | Description |
|-------|------|------|-------------|
| FileInfo | GeFileInfo | no | Wrapped file info |
| TreeLevel | int | no | Indentation level in tree view |
| IsExpanded | bool | no | Tree node expansion state |
| **LastModifiedDisplay** | **string** | **yes** | Formatted display string for modification time (read-only, derived from `FileInfo.LastModified`) |

**Format**: `yyyy/MM/dd HH:mm` — consistent with Windows Explorer's default date format in Chinese locale.

## UI State (code-behind, not persisted)

### Column Width State

| Field | Type | Description |
|-------|------|-------------|
| _nameColumnWidth | double | Current width of Name column (default: proportional) |
| _modifiedColumnWidth | double | Current width of Modification Time column (default: 150px) |
| _typeColumnWidth | double | Current width of Type column (default: 100px) |
| _isColumnResizing | bool | Whether a column resize drag is in progress |
| _resizingColumnIndex | int | Which column divider is being dragged (0=Name/Modified, 1=Modified/Type) |
| _columnResizeStartX | double | Mouse X position at drag start |
| _columnResizeStartWidth | double | Column width at drag start |

### Constants

| Name | Value | Description |
|------|-------|-------------|
| MinColumnWidth | 50.0 | Minimum width for any column in pixels |
