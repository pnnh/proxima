# Research: List View Header

## R-001: Modification Time Data Source

**Decision**: Use `System.IO.FileInfo.LastWriteTime` / `System.IO.DirectoryInfo.LastWriteTime` to populate a new `LastModified` property on `GeFileInfo`.

**Rationale**: The `System.IO` APIs are synchronous and fast for local filesystem metadata. `GeFileInfo` already uses `FileInfo`/`DirectoryInfo` in `FileService.IsHiddenFile()`, so this is consistent with the existing pattern. No need for async `StorageFile` properties.

**Alternatives considered**:
- `StorageFile.GetBasicPropertiesAsync()` — async overhead, unnecessary for local files
- `File.GetLastWriteTimeUtc()` — returns UTC, but local time matches Explorer convention

## R-002: Column Header Implementation in WinUI 3

**Decision**: Build a custom header row using a `Grid` placed above the `ListView`, with `Border` elements as column dividers that double as resize grippers. The header Grid and each ListView item template share the same `ColumnDefinition` widths (bound or synchronized via code-behind).

**Rationale**: WinUI 3 does not ship a built-in resizable column header control (unlike WPF's `GridViewColumnHeader`). A manual Grid-based approach:
- Keeps full control over visual styling and resize behavior
- Reuses the existing pointer-capture resize pattern already in MainPage (sidebar gripper)
- Avoids third-party dependencies

**Alternatives considered**:
- `ListView.Header` property — places content inside the scrollable area (breaks sticky header requirement)
- WinUI `DataGrid` community control — heavy dependency for 3 columns, overkill
- WPF-style `GridView` inside `ListView` — not available in WinUI 3

## R-003: Sticky Header During Scroll

**Decision**: Place the header Grid outside and above the `ListView` in the visual tree (separate row in the parent Grid). The header is not part of the scrollable content.

**Rationale**: By placing the header in its own `RowDefinition Height="Auto"` above the `ListView` row (`Height="*"`), it naturally stays fixed during scroll. This is simpler and more reliable than intercepting `ScrollViewer` events.

**Alternatives considered**:
- `ListView.Header` + `ScrollViewer` event to re-position — complex, fragile
- Overlay with `Canvas` — z-order issues

## R-004: Column Width Synchronization

**Decision**: Store column widths as `double` fields in code-behind. When the header column widths change (via resize), update the ListView item template column widths by setting `ColumnDefinition.Width` on each materialized item container, and update the header Grid column definitions.

**Rationale**: WinUI 3 XAML doesn't support sharing `ColumnDefinition` objects across different `Grid` instances. Code-behind synchronization is the standard approach. The existing `ContainerContentChanging` handler already accesses item containers — widths can be applied in the same phase.

**Alternatives considered**:
- Shared `ColumnDefinition` via resource — not supported in WinUI 3
- Binding to a ViewModel property — adds complexity; column resize is purely visual state

## R-005: Resize Interaction Pattern

**Decision**: Reuse the existing sidebar resize pattern: `PointerPressed` captures the pointer, `PointerMoved` updates widths in real-time, `PointerReleased` finalizes. Cursor changes to `SizeWestEast` on hover. Each divider is a narrow `Border` (6-8px wide) placed between header column cells.

**Rationale**: Identical to the working `ResizeGripper_*` code in MainPage.xaml.cs lines 909-986. Proven pattern, no new concepts.

## R-006: Double-Click Auto-Fit

**Decision**: Handle `DoubleTapped` on each column divider. On trigger, iterate visible ListView item containers, measure the content width of the target column, and set the column to `max(headerLabelWidth, maxContentWidth) + padding`.

**Rationale**: Windows Explorer auto-fits to the widest visible content. Iterating materialized containers (via `ContainerFromIndex`) is efficient since only visible items are materialized in a virtualized ListView.
