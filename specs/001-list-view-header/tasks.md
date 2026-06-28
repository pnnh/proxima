# Tasks: List View Header

**Input**: Design documents from `specs/001-list-view-header/`

**Prerequisites**: plan.md (required), spec.md (required), research.md, data-model.md, quickstart.md

**Tests**: Not requested — no test tasks included.

**Organization**: Tasks grouped by user story for independent implementation and testing.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3, US4)
- All paths relative to repository root

---

## Phase 1: Foundational (Data Model Extension)

**Purpose**: Extend existing models to support modification time display — blocks all user stories

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [x] T001 [P] Add `LastModified` property (DateTime) with INotifyPropertyChanged support to `GeFileInfo` in `windows/CsWinRTApp/Models/GeFileInfo.cs` — default to `DateTime.MinValue`, populate from filesystem `LastWriteTime`
- [x] T002 [P] Add read-only `LastModifiedDisplay` property (string, format `yyyy/MM/dd HH:mm`) to `GeFileView` in `windows/CsWinRTApp/Models/GeFileView.cs` — derived from `FileInfo.LastModified`
- [x] T003 Populate `LastModified` in `FileService.LoadFilesAsync` using `System.IO.FileInfo.LastWriteTime` for files and `DirectoryInfo.LastWriteTime` for directories in `windows/CsWinRTApp/Services/FileService.cs` (depends on T001)

**Checkpoint**: Models now carry modification time data — ready for UI work

---

## Phase 2: User Story 1 — View Column Headers in List View (Priority: P1) 🎯 MVP

**Goal**: Display a header row with Name, Modification Time, and Type columns at the top of the list view

**Independent Test**: Switch to list view on MainPage → header row visible with three column labels, data aligned under each column

### Implementation for User Story 1

- [x] T004 [US1] Add a header `Grid` row above `FileListView` in the right-side file view area of `windows/CsWinRTApp/Pages/MainPage.xaml` — place it in a new `RowDefinition Height="Auto"` before the existing row containing `FileGridView`/`FileListView`, with three columns: Name (Width="*"), Modification Time (Width="150"), Type (Width="100"). Include `TextBlock` labels: "名称", "修改时间", "类型". Set `Visibility="Collapsed"` by default (shown only in list view mode)
- [x] T005 [US1] Update `FileListView` item template in `windows/CsWinRTApp/Pages/MainPage.xaml` — restructure the item Grid columns to match the header column structure: TreeToggle+Icon+Name (Width="*"), Modification Time (Width="150"), Type (Width="100"). Add a `TextBlock x:Name="ListFileModified"` in the modification time column
- [x] T006 [US1] Update `LoadListViewFile` in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — find `ListFileModified` TextBlock via `grid.FindName()` and set its `Text` to `item.LastModifiedDisplay` (or `item.FileInfo.LastModified.ToString("yyyy/MM/dd HH:mm")`)
- [x] T007 [US1] Toggle header visibility in `ListViewButton_Click` and `GridViewButton_Click` in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — set header Grid `Visibility = Visible` when switching to list view, `Collapsed` when switching to grid view

**Checkpoint**: List view now shows a header row with three aligned columns. Header is visible only in list view mode, including when list is empty. Header stays fixed during scroll (architecturally guaranteed — header is outside the ListView scroll area, satisfying US3)

---

## Phase 3: User Story 2 — Header Visual Consistency with Windows Explorer (Priority: P2)

**Goal**: Style the header to visually match Windows Explorer's column header — dividers between columns, native platform appearance

**Independent Test**: Compare header appearance with Windows Explorer detail view — dividers visible, consistent font and background

### Implementation for User Story 2

- [x] T008 [US2] Style the header Grid in `windows/CsWinRTApp/Pages/MainPage.xaml` — add `Background="{ThemeResource CardBackgroundFillColorDefaultBrush}"`, bottom border, and insert vertical `Border` elements (Width="1", Fill=DividerStrokeColorDefaultBrush) between each column label as dividers. These divider borders will also serve as resize gripper hit targets in US4

**Checkpoint**: Header visually matches Explorer conventions with dividers and native theming

---

## Phase 4: User Story 4 — Resize Columns by Dragging Header Dividers (Priority: P2)

**Goal**: Enable drag-to-resize on column dividers with real-time feedback, minimum width enforcement, and double-click auto-fit

**Independent Test**: Hover over divider → cursor changes; drag → column resizes in real time; double-click → auto-fits to content

### Implementation for User Story 4

- [x] T009 [US4] Add column resize state fields to `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — `_nameColumnWidth` (double), `_modifiedColumnWidth` (double, default 150), `_typeColumnWidth` (double, default 100), `_isColumnResizing` (bool), `_resizingColumnIndex` (int), `_columnResizeStartX` (double), `_columnResizeStartWidth` (double), `MinColumnWidth` constant (50.0)
- [x] T010 [US4] Widen the divider Borders in the header to 6-8px and wire pointer events in `windows/CsWinRTApp/Pages/MainPage.xaml` — add `PointerEntered`, `PointerExited`, `PointerPressed`, `PointerMoved`, `PointerReleased`, `PointerCaptureLost` handlers, plus `DoubleTapped` for auto-fit. Give each divider an identifying `Tag` (e.g., `Tag="0"` for Name/Modified divider, `Tag="1"` for Modified/Type divider)
- [x] T011 [US4] Implement `ColumnDivider_PointerEntered` / `PointerExited` handlers in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — change cursor to `SizeWestEast` on enter, restore to `Arrow` on exit (when not actively resizing). Follow existing `ResizeGripper_PointerEntered` pattern
- [x] T012 [US4] Implement `ColumnDivider_PointerPressed` / `PointerMoved` / `PointerReleased` / `PointerCaptureLost` handlers in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — capture pointer on press, track `_resizingColumnIndex` from divider Tag, calculate delta from `_columnResizeStartX`, update left column width in real time, clamp to `MinColumnWidth`. Follow existing `ResizeGripper_Pointer*` pattern (depends on T009)
- [x] T013 [US4] Implement `SyncListViewColumnWidths` method in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — iterate materialized `FileListView` item containers via `ContainerFromIndex`, find inner Grid, and set its `ColumnDefinition` widths to match header column widths. Call this from `PointerMoved` handler and from `LoadListViewFile` (depends on T012)
- [x] T014 [US4] Implement `ColumnDivider_DoubleTapped` handler in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — iterate visible item containers, measure the content width of the target column (TextBlock.ActualWidth), set column width to `max(headerLabelWidth, maxContentWidth) + padding`, then call `SyncListViewColumnWidths` (depends on T013)

**Checkpoint**: Columns resize via drag with real-time feedback, respect minimum width, and auto-fit on double-click. All item data re-aligns. Widths reset on app restart (no persistence)

---

## Phase 5: User Story 3 — Header Remains Visible During Scrolling (Priority: P3)

**Goal**: Header row stays fixed at top while list items scroll

**Independent Test**: Load folder with 50+ items, scroll down, header stays pinned

### Implementation for User Story 3

- [x] T015 [US3] Verify sticky header behavior in `windows/CsWinRTApp/Pages/MainPage.xaml` — confirm the header Grid is in a separate `RowDefinition` above the `FileListView` row (not inside `ListView.Header`). If implemented correctly in T004, no additional code is needed — the header is architecturally outside the scroll area. Validate by running the app with a large file list

**Checkpoint**: Header stays fixed during scroll for lists of any length

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Edge cases and final validation

- [x] T016 Handle edge cases in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — ensure header shows with empty list, column labels truncate with `TextTrimming="CharacterEllipsis"` on narrow windows, header visibility toggles cleanly on repeated view mode switches
- [x] T017 Run all `quickstart.md` validation scenarios (V-001 through V-008) and verify pass

---

## Dependencies & Execution Order

### Phase Dependencies

- **Foundational (Phase 1)**: No dependencies — start immediately
- **US1 (Phase 2)**: Depends on Phase 1 completion — this is MVP
- **US2 (Phase 3)**: Depends on US1 (T004 header must exist to style)
- **US4 (Phase 4)**: Depends on US2 (T008 divider borders must exist as resize targets)
- **US3 (Phase 5)**: Depends on US1 (T004 architectural placement) — verification only
- **Polish (Phase 6)**: Depends on all prior phases

### User Story Dependencies

- **US1 (P1)**: Depends on Foundational only — fully independent MVP
- **US2 (P2)**: Depends on US1 (header must exist) — independent of US3, US4
- **US4 (P2)**: Depends on US2 (dividers must exist) — independent of US3
- **US3 (P3)**: Depends on US1 architecture — verification only, no new code

### Within Each User Story

- Models/data before UI
- XAML structure before code-behind logic
- Core interaction before polish

### Parallel Opportunities

- T001 and T002 can run in parallel (different files)
- T004 and T005 modify the same file (MainPage.xaml) — must be sequential
- T009 (state fields) can run in parallel with T010 (XAML events) — different files
- T011, T012, T013, T014 are sequential within code-behind (each builds on prior)

---

## Implementation Strategy

### MVP First (User Story 1 Only)

1. Complete Phase 1: Foundational (T001–T003)
2. Complete Phase 2: US1 (T004–T007)
3. **STOP and VALIDATE**: Header visible with 3 columns, data aligned, sticky during scroll
4. This alone delivers significant value — users can see what each column means

### Incremental Delivery

1. Foundational → Data model ready
2. US1 → Header display works (MVP!)
3. US2 → Explorer-style dividers and theming
4. US4 → Drag resize + auto-fit (full feature)
5. US3 → Verify sticky (already working)
6. Polish → Edge cases, final validation

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story for traceability
- US3 requires no new implementation — it's a natural result of the header placement architecture (R-003 in research.md)
- Column resize pattern reuses the existing sidebar `ResizeGripper_*` code pattern
- No test tasks generated — tests were not requested in the spec
