# Quickstart Validation: Notepad-like Text Editor

## Prerequisites

- Windows 10 1809+ or Windows 11
- Visual Studio 2022+ with WinUI / Windows App SDK workload
- .NET 8 SDK
- Repo root: open `Gliese.slnx` or the `windows/CsTextEditor` project

## Build & Run

```powershell
# From repository root (adjust VS developer shell if needed)
dotnet build windows/CsTextEditor/CsTextEditor.csproj -c Debug -p:Platform=x64
```

Or set **CsTextEditor** as startup project in Visual Studio and press **F5**.

## Validation Scenarios

Map to spec success criteria / user stories. Run after the corresponding phase lands.

### V-001: Create, Save As, Reopen (SC-001 / US1)

1. Launch app → empty document.
2. Type a short note (e.g. `hello CsTextEditor`).
3. **File → Save As…** → choose `%TEMP%\cs-text-editor-v001.txt`.
4. Close app (if prompted and clean, no dirty dialog).
5. Relaunch → **Open** the same file.
6. **Expected**: Content matches; title shows file name; dirty indicator off.

### V-002: Save overwrites path (US1)

1. Open the file from V-001.
2. Append text → title shows dirty.
3. **Save** (Ctrl+S) without picker.
4. Re-open file in another tool or re-open in app.
5. **Expected**: Disk content includes the append; dirty cleared after save.

### V-003: Unsaved changes guard (SC-002 / US2)

1. New document → type text (do not save).
2. **File → New** (or Open / close window).
3. **Expected**: Save / Don't Save / Cancel dialog.
4. **Cancel** → text remains.
5. Repeat → **Don't Save** → document cleared or replaced as appropriate.
6. Type → Save As → then New with no further edits → **Expected**: no dialog.

### V-004: Save failure retains memory (SC-006 / FR-014)

1. Open or create a document with unique text.
2. Force a failed save if possible (e.g. Save As to a read-only location / denied path).
3. **Expected**: Error dialog; text still in editor; **Save As** to a writable path succeeds.

### V-005: Syntax highlighting samples (SC-003 / US3) — Phase B

1. Add or use files under `windows/CsTextEditor/samples/` for: `.cs`, `.cpp`, `.py`, `.js`, `.ts`, `.json`, `.xml`, `.html`, `.md`.
2. Open each file.
3. **Expected**: Keywords/comments/strings distinguishable for each language; `.txt` plain.
4. Edit a highlighted file; type a new comment line.
5. **Expected**: Highlighting updates without restart.
6. **Save As** a `.py` file to `.json` (or opposite).
7. **Expected**: Mode/highlighting switches with extension.

### V-006: Find (SC-004 / US4) — Phase B

1. Open a large sample (~5,000 lines) or generate one.
2. **Find** a string known to exist mid-file.
3. **Expected**: Match selected in &lt; 2s; Find Next/Previous moves among hits.

### V-007: Word wrap and font size (US4) — Phase B

1. Open a file with long lines.
2. Toggle **Word Wrap**.
3. Zoom in/out (or menu commands).
4. **Expected**: Layout and font change; content not corrupted; still editable.

### V-008: Large file smoke (SC-005)

1. Prepare ~1 MB UTF-8 text file.
2. Open in the app.
3. **Expected**: Visible within 3s; typing remains usable (no multi-second UI freeze per keystroke).

### V-009: Markdown preview (SC-007 / US5) — Phase C only

1. Open a `.md` file with headings, list, fenced code.
2. Enable **Markdown Preview**.
3. Edit a heading in source.
4. **Expected**: Preview updates within ~1s; source caret preserved; toggle off returns source-only layout.

### V-010: Chinese IME continuous input (FR-004)

1. Launch app; confirm status shows `Editor: WinUIEdit` (or TextBox if forced).
2. Switch to Microsoft Pinyin (微软拼音) or another Chinese IME.
3. Type several continuous phrases into an empty document (composition → commit, little pause).
4. Insert mid-line into existing Chinese and mixed 中/EN text.
5. **Expected**: Caret stays at the insertion point; no spontaneous mid-sentence jumps; no deletion of surrounding characters; committed text is correct.
6. Optional A/B: set env `CSTEXTEDITOR_FORCE_TEXTBOX=1` and relaunch to compare TextBox host.

## Related artifacts

- Data model: [data-model.md](data-model.md)
- Commands: [contracts/ui-commands.md](contracts/ui-commands.md)
- Languages: [contracts/language-modes.md](contracts/language-modes.md)
- Research / control choice: [research.md](research.md)
