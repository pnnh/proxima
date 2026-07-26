# Tasks: Notepad-like Text Editor with Syntax Highlighting

**Input**: Design documents from `specs/005-notepad-syntax-editor/`

**Prerequisites**: plan.md (required), spec.md (required), research.md, data-model.md, contracts/, quickstart.md

**Tests**: Not requested — no automated test tasks included. Validation via [quickstart.md](quickstart.md).

**Organization**: Tasks grouped by user story for independent implementation and testing. Paths relative to repository root.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies on incomplete tasks)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2)
- All paths relative to repository root

---

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Folder layout under the existing empty WinUI 3 project

- [x] T001 Create directories `windows/CsTextEditor/Models/`, `windows/CsTextEditor/Services/`, `windows/CsTextEditor/Editors/`, and `windows/CsTextEditor/samples/` per plan.md project structure
- [x] T002 Verify `windows/CsTextEditor/CsTextEditor.csproj` builds for Debug x64 and remains referenced from `Gliese.slnx` (no solution change unless missing)

**Checkpoint**: Project builds; empty folders ready for source files.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Document model + editor abstraction + window shell hosting the editor — required before any user story UI flows

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [x] T003 [P] Implement `TextDocument` in `windows/CsTextEditor/Models/TextDocument.cs` with fields from data-model.md: `FilePath`, `DisplayName`, `Content`, `IsDirty`, `LanguageMode`, `EncodingName`, `HasBom`; factory helpers `CreateUntitled()` and `MarkClean()` / dirty helpers
- [x] T004 [P] Define `LanguageModeId` enum (or constants) in `windows/CsTextEditor/Models/LanguageModeId.cs` for: `Plaintext`, `Csharp`, `Cpp`, `Python`, `Javascript`, `Typescript`, `Json`, `Xml`, `Html`, `Markdown`
- [x] T005 [P] Define `ICodeEditor` in `windows/CsTextEditor/Editors/ICodeEditor.cs` with: get/set `Text`; `TextChanged` event; Select(start, length); Undo/Redo/Cut/Copy/Paste/SelectAll; WordWrap; FontSize; SetLanguageMode; expose root `FrameworkElement` for hosting
- [x] T006 Implement `PlainTextEditorAdapter` in `windows/CsTextEditor/Editors/PlainTextEditorAdapter.cs` wrapping a WinUI `TextBox` (AcceptsReturn, TextWrapping, scroll) implementing `ICodeEditor` for Phase A
- [x] T007 Wire `MainWindow.xaml` shell: `MenuBar` placeholders (File/Edit/View), content `Grid` host for editor, optional status `TextBlock`; keep Mica backdrop
- [x] T008 Wire `MainWindow.xaml.cs`: construct `TextDocument` + `ICodeEditor` (`PlainTextEditorAdapter`), place editor control in host, sync document content ↔ editor on load, set `IsDirty` on `TextChanged`, implement `UpdateTitle()` per contracts/ui-commands.md

**Checkpoint**: App launches with editable text area; typing marks dirty and updates title (`*Untitled - CsTextEditor`).

---

## Phase 3: User Story 1 — Create, Edit, and Save Plain Text (Priority: P1) 🎯 MVP

**Goal**: Notepad-class New / Open / Save / Save As with UTF-8 I/O and basic edit commands

**Independent Test**: Type → Save As → close → Open → content matches → edit → Save updates disk (quickstart V-001, V-002)

### Implementation for User Story 1

- [x] T009 [US1] Implement `DocumentIOService` in `windows/CsTextEditor/Services/DocumentIOService.cs`: load/save UTF-8 with BOM detection on read; methods return success/cancel/fail results without mutating caller document on failure (data-model.md I/O results)
- [x] T010 [US1] Implement File menu commands in `MainWindow.xaml` + `MainWindow.xaml.cs`: **New**, **Open…**, **Save**, **Save As…**, **Exit** with recommended accelerators from `specs/005-notepad-syntax-editor/contracts/ui-commands.md` (Ctrl+N/O/S, Ctrl+Shift+S)
- [x] T011 [US1] Integrate pickers in `MainWindow.xaml.cs` using WinRT `FileOpenPicker` / `FileSavePicker` (initialize with window HWND per WinUI 3 packaged app pattern); Open loads via `DocumentIOService`; Save uses path or falls back to Save As; success updates `FilePath`, `DisplayName`, clears dirty, refreshes title
- [x] T012 [US1] Implement Edit menu commands in `MainWindow.xaml` + `MainWindow.xaml.cs` delegating to `ICodeEditor`: Undo, Redo, Cut, Copy, Paste, Select All with Ctrl+Z/Y/X/C/V/A
- [x] T013 [US1] Surface I/O errors with `ContentDialog` in `MainWindow.xaml.cs` (FR-014); on Save failure keep in-memory text; on Open failure keep previous document

**Checkpoint**: Full create/edit/save/reopen loop works with plain text (US1). Still no dirty confirmations required yet if only testing Save As path carefully.

---

## Phase 4: User Story 2 — Unsaved Changes Safety (Priority: P1)

**Goal**: Prompt before discarding dirty documents on New / Open / Close

**Independent Test**: Type without save → New/Open/Close → Save / Don't Save / Cancel behave correctly (quickstart V-003)

### Implementation for User Story 2

- [x] T014 [US2] Implement unsaved-changes `ContentDialog` helper in `MainWindow.xaml.cs` (or `windows/CsTextEditor/Services/UnsavedChangesPrompt.cs`) returning Save / Don't Save / Cancel per contracts/ui-commands.md
- [x] T015 [US2] Gate **New**, **Open**, and window **Close** (`AppWindow.Closing` or `Closed`/close requested) through the prompt: Save runs Save then proceeds only if clean success; Don't Save proceeds; Cancel aborts
- [x] T016 [US2] Ensure clean documents skip the prompt on New/Open/Close in `MainWindow.xaml.cs`

**Checkpoint**: No silent data loss; SC-002 paths covered for US2.

---

## Phase 5: User Story 3 — Source Code Syntax Highlighting (Priority: P2)

**Goal**: Language-from-extension + syntax highlighting for common languages

**Independent Test**: Open samples per language → keywords/comments/strings distinct; edit updates highlight; unknown → plain (quickstart V-005)

### Implementation for User Story 3

- [x] T017 [P] [US3] Implement `LanguageModeService` in `windows/CsTextEditor/Services/LanguageModeService.cs` mapping extensions per `specs/005-notepad-syntax-editor/contracts/language-modes.md` (case-insensitive; unknown → plaintext)
- [x] T018 [P] [US3] Add sample files under `windows/CsTextEditor/samples/`: `sample.cs`, `sample.cpp`, `sample.py`, `sample.js`, `sample.ts`, `sample.json`, `sample.xml`, `sample.html`, `sample.md`, `sample.txt` with keywords/comments/strings for visual checks
- [x] T019 [US3] Spike WinUIEdit: add NuGet package `WinUIEdit` to `windows/CsTextEditor/CsTextEditor.csproj`; temporarily host `CodeEditorControl` in Debug; verify set/get text, typing, clipboard, at least one `HighlightingLanguage`; document pass/fail in a short note at `specs/005-notepad-syntax-editor/notes-winuiedit-spike.md`
- [x] T020 [US3] If spike passes: implement `WinUiEditEditorAdapter` in `windows/CsTextEditor/Editors/WinUiEditEditorAdapter.cs` implementing `ICodeEditor` (map `LanguageModeId` → control highlight key); switch `MainWindow.xaml.cs` to use it as primary editor. If spike fails: implement fallback adapter using `TextControlBox.WinUI.JuliusKirsch` in `windows/CsTextEditor/Editors/TextControlBoxEditorAdapter.cs` and switch host similarly
- [x] T021 [US3] On Open and successful Save As in `MainWindow.xaml.cs`, set document + editor language via `LanguageModeService` from file extension; call `ICodeEditor.SetLanguageMode`
- [x] T022 [US3] Confirm `PlainTextEditorAdapter` remains available as fallback host if highlighting control fails at runtime (optional switch or keep for unit isolation)

**Checkpoint**: Opening `samples/*` shows language-appropriate highlighting; Save As to another extension switches mode.

---

## Phase 6: User Story 4 — Find and Everyday Editor Comfort (Priority: P2)

**Goal**: Find next/previous, word wrap, font size zoom

**Independent Test**: Find in multi-line file; toggle wrap; zoom in/out without corrupting text (quickstart V-006, V-007)

### Implementation for User Story 4

- [x] T023 [P] [US4] Implement `FindService` in `windows/CsTextEditor/Services/FindService.cs`: case-insensitive search; next/previous from index; wrap-once then not-found; return start/length
- [x] T024 [US4] Add Find UI to `MainWindow.xaml` (simple panel or TeachingTip/flyout: query box, Next, Previous) and wire Ctrl+F, F3, Shift+F3 in `MainWindow.xaml.cs` using `FindService` + `ICodeEditor.Select`
- [x] T025 [US4] Implement View commands in `MainWindow.xaml` + `MainWindow.xaml.cs`: Word Wrap toggle; Zoom In/Out/Reset (Ctrl+Plus/Minus/0) bound to `ICodeEditor.WordWrap` and `FontSize`
- [x] T026 [US4] Show lightweight not-found feedback for Find (status bar text or non-blocking dialog) in `MainWindow.xaml.cs`

**Checkpoint**: US4 comfort features work on top of US1–US3 editor.

---

## Phase 7: User Story 5 — Markdown Highlighting and Live Preview (Priority: P3 — Future)

**Goal**: Live rendered Markdown preview pane synchronized with source (after editor core is stable)

**Independent Test**: Open `.md` → preview on → edit heading → preview updates ≤1s; toggle off (quickstart V-009)

### Implementation for User Story 5

- [x] T027 [US5] Add Markdown preview layout to `MainWindow.xaml`: split view or column with WebView2 host; Preview menu/toggle enabled only when `LanguageMode == Markdown`
- [x] T028 [US5] Add Markdown→HTML dependency (e.g. Markdig) to `windows/CsTextEditor/CsTextEditor.csproj` and implement `MarkdownPreviewService` in `windows/CsTextEditor/Services/MarkdownPreviewService.cs` (disable script; basic safe HTML shell)
- [x] T029 [US5] Wire debounced (~300–500 ms) preview refresh in `MainWindow.xaml.cs` on text change when preview enabled; preserve source caret; turn off preview restores source-only layout

**Checkpoint**: Phase C complete; SC-007 path available.

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: Edge cases, samples packaging, full validation

- [x] T030 Ensure empty file open/save works and encoding errors show dialog without wiping current document (`DocumentIOService` + `MainWindow.xaml.cs`)
- [x] T031 [P] Optionally mark `windows/CsTextEditor/samples/` as Content/CopyToOutput in `windows/CsTextEditor/CsTextEditor.csproj` so F5 can open samples easily
- [x] T032 Soft-guard very large files in `DocumentIOService` (e.g. warn/reject over ~20 MB) with clear dialog; verify 1 MB open remains usable (quickstart V-008)
- [x] T033 Run full `specs/005-notepad-syntax-editor/quickstart.md` scenarios V-001–V-008 (and V-009 if US5 done); fix gaps found

---

## Dependencies & Execution Order

### Phase Dependencies

- **Phase 1 Setup**: No dependencies
- **Phase 2 Foundational**: Depends on Setup — **BLOCKS** all user stories
- **Phase 3 US1**: Depends on Foundational
- **Phase 4 US2**: Depends on US1 File commands (New/Open/Save/Close hooks)
- **Phase 5 US3**: Depends on Foundational + US1 Open/Save As path updates; spike before permanent package commit
- **Phase 6 US4**: Depends on `ICodeEditor` selection API (Foundational + preferred after US3 if using WinUIEdit selection APIs)
- **Phase 7 US5**: Depends on US3 language modes + stable editor host
- **Phase 8 Polish**: After desired stories complete (minimum US1+US2 for MVP polish)

### User Story Dependencies

| Story | Depends on | Independently testable after |
|-------|------------|------------------------------|
| US1 (P1) | Foundational | Phase 3 checkpoint |
| US2 (P1) | US1 file commands | Phase 4 checkpoint |
| US3 (P2) | US1 open/save path | Phase 5 checkpoint |
| US4 (P2) | Foundational editor APIs | Phase 6 (can partially work on TextBox before US3) |
| US5 (P3) | US3 markdown mode | Phase 7 checkpoint |

### Parallel Opportunities

- T003, T004, T005 in Foundational can proceed in parallel
- T017 and T018 in US3 can proceed in parallel
- T023 can start while Find UI shell is designed
- US4 FindService (T023) can be written in parallel with US3 spike if interfaces stable
- Sample files (T018) never block other work

---

## Parallel Example: Foundational

```text
# Different files — safe in parallel after T001:
T003  Models/TextDocument.cs
T004  Models/LanguageModeId.cs
T005  Editors/ICodeEditor.cs
# Then sequential:
T006  PlainTextEditorAdapter (needs T005)
T007–T008  MainWindow host (needs T003, T006)
```

## Parallel Example: User Story 3

```text
T017  LanguageModeService.cs
T018  samples/*.*
# After both + US1:
T019  WinUIEdit spike (csproj + temporary host)
T020  Adapter + switch host
T021  Wire language on Open/Save As
```

---

## Implementation Strategy

### MVP First (US1 + US2)

1. Phase 1 Setup  
2. Phase 2 Foundational  
3. Phase 3 US1 — **demoable plain Notepad**  
4. Phase 4 US2 — **safe Notepad**  
5. **STOP and validate** quickstart V-001–V-004  

### Incremental Delivery

1. MVP (US1+US2) → demo  
2. US3 highlighting → demo with samples  
3. US4 Find/wrap/zoom → daily usability  
4. US5 Markdown preview → future differentiator  
5. Polish (T030–T033) before release candidates  

### Suggested MVP Scope

**Ship MVP after Phase 4 (T001–T016)** — plain-text Notepad with dirty-state protection. Highlighting and Find are valuable Phase B increments, not required for first internal demo.

---

## Notes

- Do not add ScintillaNET HWND hosting; follow research.md (WinUIEdit or TextControlBox).
- Keep logic in `Services/` / `Models/` / `Editors/`; `MainWindow` orchestrates only.
- No automated tests required unless product later asks for them.
- Commit after each task or logical group; stop at any checkpoint to validate.
