# Tasks: File Context Menu

**Input**: Design documents from `specs/002-file-context-menu/`

**Prerequisites**: plan.md (required), spec.md (required), research.md, data-model.md, quickstart.md

**Tests**: Not requested — no test tasks included.

**Organization**: Tasks grouped by user story for independent implementation and testing.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3)
- All paths relative to repository root

---

## Phase 1: Foundational (Service Layer)

**Purpose**: Add Recycle Bin delete capability to FileService — blocks US2 (delete action)

**⚠️ CRITICAL**: Delete service must exist before context menu delete handler can use it

- [x] T001 Add `MoveToRecycleBin(string path, bool isDirectory)` method to `FileService` in `windows/CsWinRTApp/Services/FileService.cs` — use `Microsoft.VisualBasic.FileIO.FileSystem.DeleteFile` with `UIOption.OnlyErrorDialogs` and `RecycleOption.SendToRecycleBin` for files, `FileSystem.DeleteDirectory` with same options for directories. Return `bool` success. Catch `IOException`, `UnauthorizedAccessException`, `FileNotFoundException` and rethrow with user-friendly messages. Add `using Microsoft.VisualBasic.FileIO;` import

**Checkpoint**: FileService can move files/directories to Recycle Bin

---

## Phase 2: User Story 1 — Right-Click Context Menu (Priority: P1) 🎯 MVP

**Goal**: Display a context menu when right-clicking file/directory items in grid view and list view

**Independent Test**: Right-click any item in either view → context menu appears at cursor; click elsewhere → menu closes

### Implementation for User Story 1

- [x] T002 [US1] Define a `MenuFlyout` resource named `FileContextMenu` in `windows/CsWinRTApp/Pages/MainPage.xaml` — add it as a page-level resource (`Page.Resources`) with a single `MenuFlyoutItem` labeled "删除" with icon glyph &#xE74D; (Delete) and Click handler `DeleteMenuItem_Click`
- [x] T003 [US1] Add `_contextMenuTargetItem` field (`GeFileView?`) to `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — stores which item was right-clicked so the menu click handler knows the target
- [x] T004 [US1] Add `RightTapped="FileContainer_RightTapped"` to the `Border` element in the GridView item template in `windows/CsWinRTApp/Pages/MainPage.xaml`
- [x] T005 [US1] Implement `FileContainer_RightTapped` handler in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — retrieve `GeFileView` from `Border.Tag`, set `_contextMenuTargetItem`, get the `FileContextMenu` flyout from page resources, and call `flyout.ShowAt(sender, position)` using `e.GetPosition(sender)` (depends on T002, T003)
- [x] T006 [US1] Add `RightTapped="FileListItem_RightTapped"` to the outer `Grid` in the ListView item template in `windows/CsWinRTApp/Pages/MainPage.xaml`
- [x] T007 [US1] Implement `FileListItem_RightTapped` handler in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — walk from `sender` Grid up to `ListViewItem` container, get the `GeFileView` from `FileListView.ItemFromContainer()`, set `_contextMenuTargetItem`, show the `FileContextMenu` flyout at cursor position (depends on T002, T003)

**Checkpoint**: Right-clicking any file/directory in either grid or list view shows a context menu with "删除". Menu closes on click-away or Escape. No menu appears on empty area (RightTapped only fires on items).

---

## Phase 3: User Story 2 — Delete to Recycle Bin (Priority: P1)

**Goal**: Clicking "删除" moves the item to Recycle Bin and removes it from the view

**Independent Test**: Right-click file → "删除" → file disappears from view → file found in Windows Recycle Bin

### Implementation for User Story 2

- [x] T008 [US2] Implement `DeleteMenuItem_Click` handler in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — check `_contextMenuTargetItem` is not null, call `DeleteFileWithConfirmation(_contextMenuTargetItem)` async method (depends on T001, T005 or T007)
- [x] T009 [US2] Implement `DeleteFileWithConfirmation(GeFileView item)` async method in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — call `_fileService.MoveToRecycleBin(item.FileInfo.FilePath, item.FileInfo.IsDirectory)`, on success remove `item` from `FilesCollection` and update `StatusBarText` to "已删除: {filename}". On failure, show error via `ContentDialog` with the exception message. Wrap in try/catch for all exceptions (depends on T001)

**Checkpoint**: Delete action works end-to-end: file moves to Recycle Bin, disappears from view, error shown on failure

---

## Phase 4: User Story 3 — Confirmation Before Delete (Priority: P2)

**Goal**: Show a confirmation dialog before executing any delete operation

**Independent Test**: Click "删除" → confirmation dialog shows file name → confirm → deletes; cancel → no change

### Implementation for User Story 3

- [x] T010 [US3] Add confirmation dialog to `DeleteFileWithConfirmation` in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — before calling `MoveToRecycleBin`, create a `ContentDialog` with `XamlRoot = this.XamlRoot`, Title "确认删除", Content showing the item name ("确定要将 '{filename}' 移至回收站吗?"), PrimaryButtonText "删除", CloseButtonText "取消". Only proceed with delete if result is `ContentDialogResult.Primary` (modifies T009)

**Checkpoint**: Every delete operation is preceded by a confirmation dialog. Cancel prevents deletion.

---

## Phase 5: Polish & Cross-Cutting Concerns

**Purpose**: Edge cases and final validation

- [x] T011 Handle edge case in `DeleteFileWithConfirmation` in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` — before deleting, verify the file/directory still exists (`File.Exists` / `Directory.Exists`). If not, show "文件不存在" error, remove the stale item from `FilesCollection`, and skip the delete operation
- [x] T012 Run all `quickstart.md` validation scenarios (V-001 through V-008) and verify pass

---

## Dependencies & Execution Order

### Phase Dependencies

- **Foundational (Phase 1)**: No dependencies — start immediately
- **US1 (Phase 2)**: No dependency on Phase 1 — context menu can be wired before delete handler exists
- **US2 (Phase 3)**: Depends on Phase 1 (MoveToRecycleBin service) AND US1 (menu click handler)
- **US3 (Phase 4)**: Modifies US2's handler — depends on Phase 3
- **Polish (Phase 5)**: Depends on all prior phases

### User Story Dependencies

- **US1 (P1)**: Fully independent — context menu display, no service dependency
- **US2 (P1)**: Depends on US1 (menu must exist) and Phase 1 (delete service)
- **US3 (P2)**: Depends on US2 (modifies the delete handler to add confirmation step)

### Within Each User Story

- XAML changes before code-behind logic
- Service layer before UI handlers that call it

### Parallel Opportunities

- T001 (FileService) and T002 (XAML flyout) can run in parallel — different files
- T004 and T006 can run in parallel — both add RightTapped to different templates in same file but different locations
- T003 is a single field addition — fast, no dependencies

---

## Implementation Strategy

### MVP First (User Story 1 + 2)

1. Complete Phase 1: Foundational (T001)
2. Complete Phase 2: US1 (T002–T007) — context menu appears
3. Complete Phase 3: US2 (T008–T009) — delete works
4. **STOP and VALIDATE**: Right-click → delete → file in Recycle Bin
5. This delivers full delete functionality

### Incremental Delivery

1. Foundational → Delete service ready
2. US1 → Context menu displays (MVP for interaction)
3. US2 → Delete action works (MVP for value!)
4. US3 → Confirmation dialog (safety layer)
5. Polish → Edge cases, validation

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story for traceability
- No test tasks generated — tests were not requested in the spec
- The `MenuFlyout` is defined once as a page resource and reused for both views
- `Microsoft.VisualBasic.FileIO` is part of the .NET runtime — no NuGet package needed
