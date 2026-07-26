# Feature Specification: Notepad-like Text Editor with Syntax Highlighting

**Feature Branch**: `005-notepad-syntax-editor`

**Created**: 2026-07-26

**Status**: Draft

**Input**: User description: "windows\\CsTextEditor是一个空的WinUI3项目，它属于根目录下Gliese.slnx解决方案。现在我计划将CsTextEditor逐步改造成一个纯文本编辑器，类似Windows自带的Notepad应用。但是我希望它能够支持对常见语言源代码高亮功能，并且它未来要支持Markdown文件的语法高亮和实时预览。我考虑过集成像ScintilaKit这类的框架来实现以上目的。分析以上需求的可行性，给出一个初步的实现方案，先不要执行。"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Create, Edit, and Save Plain Text (Priority: P1)

A user launches the text editor, types or pastes text into a blank document, and saves it to a chosen path. Later they reopen the same file, make changes, and save again. The experience matches everyday Notepad use: create new, open existing, save, save as, basic clipboard and undo/redo.

**Why this priority**: Without reliable document lifecycle and basic editing, the app has no product value. This is the MVP slice.

**Independent Test**: Launch app → type text → Save As → close → Open the file → confirm content matches → edit → Save → confirm file on disk is updated.

**Acceptance Scenarios**:

1. **Given** the app has just launched, **When** the user types text into the editor, **Then** the text appears immediately and the window indicates the document is unsaved or new.
2. **Given** a new or modified document, **When** the user chooses Save As and picks a path, **Then** the full document content is written to that path and the title reflects the file name.
3. **Given** an already saved document with further edits, **When** the user chooses Save, **Then** the existing file is overwritten with the current content without prompting for a new path.
4. **Given** no open file path, **When** the user chooses Save, **Then** the app behaves like Save As (prompts for a path).
5. **Given** a text file on disk, **When** the user chooses Open and selects it, **Then** the full content loads into the editor and the window title shows the file name.
6. **Given** edited text, **When** the user uses Undo, Redo, Cut, Copy, and Paste, **Then** each action behaves as in a standard desktop text editor.

---

### User Story 2 - Unsaved Changes Safety (Priority: P1)

Before discarding work (New, Open, or Close), the user is warned if the document has unsaved changes and can save, discard, or cancel.

**Why this priority**: Prevents silent data loss; required for a trustworthy Notepad-class app.

**Independent Test**: Type text without saving → attempt New/Open/Close → verify prompt → choose Cancel and confirm content remains.

**Acceptance Scenarios**:

1. **Given** unsaved changes, **When** the user starts a New document, Open, or closes the window, **Then** a confirmation offers Save / Don't Save / Cancel.
2. **Given** that prompt, **When** the user chooses Cancel, **Then** the current document remains open and unchanged.
3. **Given** that prompt, **When** the user chooses Don't Save, **Then** the requested action proceeds and previous content is discarded.
4. **Given** no unsaved changes, **When** the user New/Open/Closes, **Then** no confirmation prompt appears.

---

### User Story 3 - Source Code Syntax Highlighting (Priority: P2)

When the user opens or saves a file whose type is a supported programming or markup language, the editor colors keywords, comments, strings, and other common token types so code is easier to read. The user can still edit the file freely; highlighting updates as they type (or shortly after typing stops).

**Why this priority**: Differentiator from stock Notepad; builds on a working plain-text editor and is the main “common language” value for this product.

**Independent Test**: Open sample files for each supported language → confirm distinct visual highlighting for keywords/comments/strings → edit and confirm highlighting remains coherent.

**Acceptance Scenarios**:

1. **Given** a supported source file is opened (language inferred from extension or content type), **When** the document is displayed, **Then** keywords, comments, and string literals are visually distinct from plain text.
2. **Given** a highlighted document, **When** the user types new code, **Then** highlighting updates without requiring a full app restart.
3. **Given** a plain `.txt` or unrecognized type, **When** the file is opened, **Then** the editor shows unhighlighted plain text (no error).
4. **Given** the user renames or Save As to a different supported extension, **When** the path type changes, **Then** highlighting switches to the matching language mode (or plain text if unsupported).

---

### User Story 4 - Find and Everyday Editor Comfort (Priority: P2)

The user can find text within the current document, toggle word wrap, and adjust font size for readability—core comfort features expected of a Notepad-class tool.

**Why this priority**: Completes daily usability after open/save and highlighting; lower than P1 document safety but still essential.

**Independent Test**: Open a multi-line file → Find a known string → toggle word wrap → change font size → confirm all work without corrupting content.

**Acceptance Scenarios**:

1. **Given** an open document, **When** the user opens Find and enters a search string that exists, **Then** the editor navigates to a matching occurrence and highlights it.
2. **Given** Find is active, **When** the user finds next/previous, **Then** the selection moves among matches (or indicates no further match).
3. **Given** long lines, **When** the user enables word wrap, **Then** lines wrap within the view; disabling restores horizontal scrolling behavior as appropriate.
4. **Given** any document, **When** the user increases or decreases font size, **Then** all editor text scales and remains fully editable.

---

### User Story 5 - Markdown Highlighting and Live Preview (Priority: P3 — Future)

For Markdown files, the user sees syntax highlighting in the source view and can open a live rendered preview that updates as they edit. This story is explicitly deferred after the plain-text MVP and general source highlighting.

**Why this priority**: Explicitly “future” in the product intent; depends on a stable editor core and general highlighting pipeline.

**Independent Test** (when implemented): Open a `.md` file → confirm Markdown-oriented highlighting → open preview → edit source → preview reflects changes without manual refresh.

**Acceptance Scenarios**:

1. **Given** a Markdown file is open, **When** the source view is shown, **Then** headings, lists, links, and fenced code blocks are visually distinguished.
2. **Given** Markdown source is open, **When** the user enables preview, **Then** a rendered view of the document is shown.
3. **Given** preview is visible, **When** the user edits the Markdown source, **Then** the rendered preview updates within a short, user-acceptable delay without losing caret position in the source.
4. **Given** preview is open, **When** the user disables preview, **Then** the layout returns to source-only editing.

---

### Edge Cases

- Empty files open and save correctly (zero-length content allowed).
- Very large text files: the app remains usable for typical personal documents (see Success Criteria); if a file cannot be loaded, the user sees a clear error and the previous document is not silently corrupted.
- Files with mixed or unexpected encodings: prefer correct display of common encodings (UTF-8 default; detect BOM when present); if decoding fails, show an error rather than garbage without warning.
- File modified on disk by another program while open: on next save, either overwrite safely or warn—do not crash.
- Read-only or permission-denied paths: show a clear message; document remains in memory for Save As elsewhere.
- Invalid or missing path on Open: cancel or error without crashing.
- Concurrent unsaved “New” after failed save: user can still Save As to another location.
- Unsupported language extension: plain text mode, no crash.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The application MUST provide a desktop window dedicated to editing a single text document at a time (Notepad-like single-document model for this phase).
- **FR-002**: Users MUST be able to create a new empty document, open an existing text file from disk, save to the current path, and save to a new path.
- **FR-003**: The application MUST load and store document content as text without requiring a proprietary file format.
- **FR-004**: Users MUST be able to type, select, cut, copy, paste, undo, and redo within the document.
- **FR-005**: The application MUST track whether the current document has unsaved changes and prompt before actions that would discard those changes (New, Open, Close).
- **FR-006**: The window title (or equivalent chrome) MUST identify the current file name and indicate unsaved state in a clear way.
- **FR-007**: The application MUST support finding a search string within the current document and navigating among matches.
- **FR-008**: Users MUST be able to toggle word wrap for the editor view.
- **FR-009**: Users MUST be able to adjust the editor font size for readability.
- **FR-010**: The application MUST apply syntax highlighting for a defined set of common languages when the document type is recognized (at minimum: C/C++, C#, Python, JavaScript/TypeScript, JSON, XML/HTML, Markdown, and plain text).
- **FR-011**: Language mode MUST be determined primarily from the file extension; unrecognized types MUST open as plain text.
- **FR-012**: Syntax highlighting MUST remain available while the user continues to edit (incremental or near-real-time update).
- **FR-013**: The application MUST default to UTF-8 for saving new files and MUST correctly open files that use UTF-8 (with or without BOM) when possible.
- **FR-014**: File I/O failures (not found, access denied, disk full) MUST surface a user-visible error without terminating the application unexpectedly.
- **FR-015** (Future): For Markdown documents, the application MUST support source syntax highlighting and a user-toggleable live rendered preview that stays synchronized with edits.
- **FR-016** (Out of scope this phase): Multi-tab documents, project folders, language servers / IntelliSense, collaborative editing, and cloud sync are not required.

### Key Entities

- **Document**: The in-memory text buffer currently being edited; attributes include content, optional file path, dirty flag, and language mode.
- **Language Mode**: The highlighting profile applied to the document (plain text or a supported language), usually derived from file extension.
- **Editor Session**: The running window state: open document, find UI state, word-wrap and font-size preferences for the session (persistence of preferences may be added later; not required for MVP).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A new user can create a file, type a short note, Save As, close the app, reopen the file, and verify content in under 2 minutes without documentation.
- **SC-002**: Unsaved-change prompts appear in 100% of New/Open/Close paths when the document is dirty, and never when it is clean.
- **SC-003**: For each language in the supported set, a representative sample file shows distinguishable highlighting for at least keywords, comments, and strings (where those constructs exist in the language).
- **SC-004**: Find locates a known match in a 5,000-line sample document in under 2 seconds on a typical developer PC.
- **SC-005**: Opening and displaying a 1 MB UTF-8 text file completes within 3 seconds on a typical developer PC, and the UI remains responsive enough for continuous typing.
- **SC-006**: After a deliberate access-denied save, the user still has their in-memory text and can complete Save As to another path without restarting.
- **SC-007** (Future Markdown): With preview enabled, visible source edits appear in the rendered view within 1 second under normal typing for a medium-length Markdown document (~2,000 words).

## Assumptions

- The product surface is the existing empty `windows/CsTextEditor` app in the `Gliese.slnx` solution; this phase ships as a standalone editor window, not an embedded control inside the main file manager.
- Single-document model matches classic Notepad for the first deliverable; multi-document tabs are deferred.
- “Common languages” for MVP highlighting are: C/C++, C#, Python, JavaScript/TypeScript, JSON, XML/HTML, Markdown, and plain text. Additional languages can be added later without changing the product story.
- Markdown **live preview** is a planned follow-on (P3), not part of the first shippable MVP; Markdown may still receive source highlighting earlier as part of FR-010.
- Built-in OS rich-text or HTML editing is not the goal; the product is a **plain text** editor with optional display highlighting and (later) Markdown preview.
- No authentication, multi-user accounts, or network services are required.
- Session-level font size and wrap settings need not persist across restarts for MVP (nice-to-have later).
- Choice of concrete editor component / highlighting engine is a planning and design concern; the specification only requires the user-visible behaviors above.
- Deep integration with the main Windows file manager (open-with, preview pane host) may come later and is not required to accept this feature.

## Scope Boundaries

| In scope (phased) | Out of scope (this feature) |
|-------------------|-----------------------------|
| Notepad-like open/edit/save | IDE features (debug, build, LSP) |
| Syntax highlighting for common languages | Plugin marketplace |
| Find, wrap, font size | Diff/merge UI |
| Future Markdown live preview | Real-time collaboration |
| Single document | Multi-window/tab workspace (deferred) |
| Local disk files | Remote/cloud-only documents |
