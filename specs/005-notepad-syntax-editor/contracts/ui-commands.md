# UI Command Contract: CsTextEditor

Surface contract for menus, accelerators, and dialogs. Implementation may bind to XAML `MenuBar` / keyboard accelerators; behavior must match this contract.

## Window chrome

| Element | Contract |
|---------|----------|
| Title | `{DisplayName} - CsTextEditor` when clean; `*{DisplayName} - CsTextEditor` when dirty (or equivalent clear dirty indicator) |
| Backdrop | Existing Mica (retain) |

## File commands

| Command | Accelerator (recommended) | Behavior |
|---------|---------------------------|----------|
| **New** | Ctrl+N | If dirty → confirm. Then empty document, `FilePath=null`, `DisplayName=Untitled`, `LanguageMode=plaintext`, clean. |
| **Open…** | Ctrl+O | If dirty → confirm. Picker → load full text → set path/name/language → clean. On failure, keep previous document. |
| **Save** | Ctrl+S | If no path → same as Save As. Else write content to path; clear dirty on success. |
| **Save As…** | Ctrl+Shift+S | Picker → write → set path/name/language from new extension → clear dirty on success. |
| **Exit** | Alt+F4 / close | If dirty → confirm; Cancel aborts close. |

### Unsaved changes dialog

| Choice | Effect |
|--------|--------|
| **Save** | Run Save (or Save As if untitled); if save succeeds, proceed with pending action; if save fails/cancels, abort pending action |
| **Don't Save** | Proceed with pending action; discard in-memory changes |
| **Cancel** | Abort pending action |

## Edit commands

| Command | Accelerator | Behavior |
|---------|-------------|----------|
| **Undo** | Ctrl+Z | Editor undo |
| **Redo** | Ctrl+Y | Editor redo |
| **Cut** | Ctrl+X | Selection → clipboard, remove |
| **Copy** | Ctrl+C | Selection → clipboard |
| **Paste** | Ctrl+V | Insert clipboard text |
| **Select All** | Ctrl+A | Select entire document |
| **Find…** | Ctrl+F | Focus find UI |
| **Find Next** | F3 | Next match from caret/last index |
| **Find Previous** | Shift+F3 | Previous match |

Find matching: case-sensitive default **false** for MVP (document choice in impl); wrap around end of document once then report “not found” via status or dialog.

## View commands

| Command | Accelerator (recommended) | Behavior |
|---------|---------------------------|----------|
| **Word Wrap** | (none required) | Toggle wrap on editor |
| **Zoom In** | Ctrl+Plus | Increase font size |
| **Zoom Out** | Ctrl+Minus | Decrease font size |
| **Reset Zoom** | Ctrl+0 | Default font size |
| **Markdown Preview** (Phase C) | (optional) | Toggle preview pane when language is Markdown; no-op or disabled otherwise |

## Error presentation

| Situation | UI |
|-----------|-----|
| Open/save I/O error | Modal dialog with short message; app continues |
| Decode failure | Modal dialog; previous document retained |
| Find no match | Non-destructive feedback (status text or lightweight dialog) |

## Non-goals (this contract)

- Print
- Multiple windows/tabs
- Encoding picker UI
- Plugin commands
