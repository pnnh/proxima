# Feature Specification: File Context Menu

**Feature Branch**: `002-file-context-menu`

**Created**: 2026-06-28

**Status**: Draft

**Input**: User description: "在CsWinRTApp主页文件网格和列表视图中增加右键菜单功能，右键点击文件或目录弹出菜单。其中包含删除菜单项，点击后可以删除文件或目录。注意并非永久删除，而是将文件移动至回收站。"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Right-Click Context Menu on Files and Directories (Priority: P1)

When the user right-clicks on a file or directory item in either the grid view or list view on MainPage, a context menu appears at the cursor position. The menu provides relevant actions for the selected item. This gives users quick access to common file operations without navigating through toolbars.

**Why this priority**: The context menu is the core interaction pattern. Without it, no file operations can be performed via right-click — this is the foundational capability everything else builds on.

**Independent Test**: Can be tested by right-clicking any file or directory in either grid or list view and verifying a context menu appears at the cursor position.

**Acceptance Scenarios**:

1. **Given** the user is in grid view with files loaded, **When** the user right-clicks a file item, **Then** a context menu appears at the cursor position.
2. **Given** the user is in list view with files loaded, **When** the user right-clicks a directory item, **Then** a context menu appears at the cursor position.
3. **Given** a context menu is open, **When** the user clicks elsewhere or presses Escape, **Then** the context menu closes.
4. **Given** the user is in either view, **When** the user right-clicks on an empty area (not on a file/directory), **Then** no context menu appears.

---

### User Story 2 - Delete to Recycle Bin (Priority: P1)

The context menu includes a "Delete" menu item. When the user clicks "Delete", the selected file or directory is moved to the Windows Recycle Bin (not permanently deleted). After the operation, the file/directory is removed from the current view and the list refreshes to reflect the change.

**Why this priority**: Delete is the explicitly requested action and the first concrete operation in the context menu. Moving to Recycle Bin ensures safety — users can recover accidentally deleted items.

**Independent Test**: Can be tested by right-clicking a file, selecting "Delete", then checking that the item disappears from the view and appears in the Windows Recycle Bin.

**Acceptance Scenarios**:

1. **Given** the context menu is open on a file, **When** the user clicks "Delete", **Then** the file is moved to the Recycle Bin and removed from the current view.
2. **Given** the context menu is open on a directory, **When** the user clicks "Delete", **Then** the directory and all its contents are moved to the Recycle Bin and removed from the current view.
3. **Given** the user clicks "Delete" on a file, **When** the operation completes, **Then** the deleted item can be found in the Windows Recycle Bin and restored from there.
4. **Given** the user clicks "Delete" on a read-only or in-use file, **When** the operation fails, **Then** the user sees an error message explaining why the deletion failed, and the file remains in the view unchanged.

---

### User Story 3 - Confirmation Before Delete (Priority: P2)

Before executing a delete operation, the system shows a confirmation dialog asking the user to confirm the action. This prevents accidental deletions.

**Why this priority**: Confirmation is a standard safety pattern for destructive actions. It's secondary because the delete operation itself must work first, but critical for user confidence.

**Independent Test**: Can be tested by selecting "Delete" from the context menu and verifying a confirmation dialog appears before the file is actually moved to the Recycle Bin.

**Acceptance Scenarios**:

1. **Given** the user clicks "Delete" from the context menu, **When** the confirmation dialog appears, **Then** it clearly states which item will be deleted (showing the file/directory name).
2. **Given** the confirmation dialog is showing, **When** the user confirms the action, **Then** the item is moved to the Recycle Bin.
3. **Given** the confirmation dialog is showing, **When** the user cancels, **Then** no deletion occurs and the item remains in the view.

---

### Edge Cases

- What happens when the user right-clicks on a file that was deleted by another process between loading and clicking? The system should show an error message indicating the file no longer exists and refresh the view.
- What happens when deleting a directory that contains files currently open by another application? The system should show an appropriate error and leave the directory in the view.
- What happens when the user rapidly right-clicks different items? Only the most recent context menu should be visible — previous menus should close automatically.
- What happens when the Recycle Bin is full or disabled? The system should show an error message explaining the delete could not be completed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: System MUST display a context menu when the user right-clicks on a file or directory item in grid view.
- **FR-002**: System MUST display a context menu when the user right-clicks on a file or directory item in list view.
- **FR-003**: The context menu MUST contain a "Delete" (删除) menu item.
- **FR-004**: The "Delete" action MUST move the selected file or directory to the Windows Recycle Bin (not permanently delete).
- **FR-005**: After a successful delete, the item MUST be removed from the current file view and the status bar MUST update to reflect the change.
- **FR-006**: A confirmation dialog MUST appear before executing the delete operation, showing the name of the item to be deleted.
- **FR-007**: If the delete operation fails (permission denied, file in use, file not found), the system MUST display an error message and leave the view unchanged.
- **FR-008**: The context menu MUST NOT appear when right-clicking on empty space (area without file/directory items).
- **FR-009**: The context menu MUST close when the user clicks elsewhere or presses Escape.
- **FR-010**: The context menu behavior MUST be consistent across both grid view and list view.

### Key Entities

- **Context Menu**: A popup menu appearing at the cursor position with action items relevant to the selected file/directory.
- **Delete Action**: Moves a file or directory to the Windows Recycle Bin, with confirmation prompt and error handling.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Users can access the context menu within 1 second of right-clicking (menu appears instantly with no perceptible delay).
- **SC-002**: 100% of delete operations move files to the Recycle Bin, not permanently delete them — verified by recovering the file from Recycle Bin after deletion.
- **SC-003**: The confirmation dialog appears before every delete operation — zero cases of immediate deletion without user confirmation.
- **SC-004**: Failed delete operations display a user-friendly error message in 100% of failure cases (no silent failures or unhandled exceptions).
- **SC-005**: The file view updates within 1 second after a successful delete — the deleted item disappears and the remaining items re-layout correctly.

## Assumptions

- The application has sufficient permissions to move files to the Recycle Bin via the operating system's standard mechanism.
- The context menu follows the native Windows visual conventions (standard system menu appearance).
- The "Delete" menu item uses a standard delete icon and the label "删除" (Chinese) consistent with the application's existing locale.
- Future context menu items (e.g., Rename, Copy, Properties) may be added later — the context menu is designed to be extensible, but only "Delete" is in scope for this feature.
- Multi-select delete (selecting multiple files then right-clicking) is out of scope — the context menu operates on a single item at a time.
