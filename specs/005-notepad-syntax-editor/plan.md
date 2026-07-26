# Implementation Plan: Notepad-like Text Editor with Syntax Highlighting

**Branch**: `005-notepad-syntax-editor` | **Date**: 2026-07-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/005-notepad-syntax-editor/spec.md`

## Summary

Transform the empty WinUI 3 project `windows/CsTextEditor` (in `Gliese.slnx`) into a single-document Notepad-class plain-text editor. Ship in phases: (A) document lifecycle + basic editing, (B) syntax highlighting for common languages plus Find/wrap/font, (C later) Markdown live preview. Prefer a Scintilla-based WinUI control (**WinUIEdit**) behind a thin editor abstraction so Phase A can progress with a stock control if the package spike fails; avoid raw WinForms ScintillaNET HWND hosting.

## Technical Context

**Language/Version**: C# / .NET 8.0 (`net8.0-windows10.0.19041.0`)

**Primary Dependencies**:
- Microsoft.WindowsAppSDK (existing project; currently 2.3.1)
- WinUI 3 XAML
- Phase B primary candidate: **WinUIEdit** (NuGet `WinUIEdit` — Scintilla/Lexilla port for WinUI 3)
- Phase B fallback: **TextControlBox.WinUI.JuliusKirsch**
- Phase C (future): WebView2 + Markdown→HTML library (e.g. Markdig) — not required for MVP

**Storage**: Local filesystem only (open/save plain text). No database. Session preferences (font size, wrap) optional later via `LocalSettings`.

**Testing**: Manual validation via [quickstart.md](quickstart.md); optional unit tests for pure C# helpers (language mapping, dirty-state logic) if added later. No automated UI test project required for this plan.

**Target Platform**: Windows 10 1809+ / Windows 11; x86, x64, ARM64 (match existing csproj RIDs)

**Project Type**: Desktop WinUI 3 packaged app (`WinExe` + MSIX tooling already present)

**Performance Goals** (from spec SC-004/SC-005):
- Find in ~5,000-line file &lt; 2s
- Open/display 1 MB UTF-8 file &lt; 3s; continuous typing remains responsive

**Constraints**:
- Single document per window (no tabs this phase)
- UTF-8 default; BOM detection on open
- No LSP / IntelliSense / multi-root workspace
- Markdown live preview deferred (P3)
- Constitution is a template placeholder — no extra governance gates

**Scale/Scope**: One app project; ~8–15 new source files under `windows/CsTextEditor/`; no changes required to `CsWinRTApp` for MVP

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

Constitution file (`.specify/memory/constitution.md`) is a **template placeholder** with no project-specific principles. Gate **passes by default**.

**Post-design re-check**: Design stays inside existing `CsTextEditor` project, minimizes dependencies, phases complexity (TextBox → editor control → preview). No unjustified multi-project split. Gate remains **PASS**.

## Project Structure

### Documentation (this feature)

```text
specs/005-notepad-syntax-editor/
├── plan.md              # This file
├── research.md          # Phase 0
├── data-model.md        # Phase 1
├── quickstart.md        # Phase 1
├── contracts/           # Phase 1
│   ├── ui-commands.md
│   └── language-modes.md
└── tasks.md             # Phase 2 (/speckit-tasks — not created here)
```

### Source Code (repository root)

```text
windows/CsTextEditor/
├── App.xaml / App.xaml.cs
├── MainWindow.xaml / MainWindow.xaml.cs   # Shell: menu, title, host editor, find UI
├── Models/
│   └── TextDocument.cs                   # Path, Content, IsDirty, LanguageMode, Encoding
├── Services/
│   ├── DocumentIOService.cs              # Open/save UTF-8 (+ BOM detect)
│   ├── LanguageModeService.cs            # Extension → LanguageMode
│   └── FindService.cs                    # Search next/previous in text
├── Editors/
│   ├── ICodeEditor.cs                    # Abstraction: text, selection, wrap, font, language
│   ├── PlainTextEditorAdapter.cs         # Phase A: wrap WinUI TextBox
│   └── WinUiEditEditorAdapter.cs         # Phase B: wrap WinUIEdit CodeEditorControl
├── Assets/                               # Existing logos
├── samples/                              # Optional sample files for manual highlight checks
│   ├── sample.cs
│   ├── sample.py
│   ├── sample.md
│   └── ...
├── CsTextEditor.csproj
└── Package.appxmanifest

Gliese.slnx                               # Already references CsTextEditor — no structural change
```

**Structure Decision**: Single-project layout under `windows/CsTextEditor`. Keep document/IO/language logic in small service types; keep UI in `MainWindow`. Editor control is behind `ICodeEditor` so Phase A and Phase B do not rewrite the document lifecycle.

## Implementation Phases (mapped to user stories)

| Phase | Spec stories | Deliverable |
|-------|--------------|-------------|
| **A — Notepad MVP** | US1, US2 | New/Open/Save/Save As, dirty prompts, clipboard/undo via control, title bar |
| **B — Highlight + comfort** | US3, US4 | Language modes, syntax highlight, Find, word wrap, font size |
| **C — Markdown preview** | US5 | Split view + live preview (post-MVP) |

### Phase A details

1. Layout `MainWindow`: menu bar (File / Edit / View), content host, optional status line.
2. `TextDocument` + dirty tracking from text change events.
3. `DocumentIOService` with `FileOpenPicker` / `FileSavePicker` (or StorageFile APIs consistent with packaged app).
4. Close/New/Open gate via `ContentDialog` (Save / Don't Save / Cancel).
5. `ICodeEditor` + `PlainTextEditorAdapter` so later swap is mechanical.

### Phase B details

1. **Spike** (1–2 days): NuGet `WinUIEdit` in Debug, set text, `HighlightingLanguage`, confirm Mica window + focus + copy/paste. Record result in implementation notes or ADR if needed.
2. If spike OK → `WinUiEditEditorAdapter`; remove TextBox from main path (keep adapter for fallback optional).
3. If spike fails → evaluate `TextControlBox.WinUI.JuliusKirsch`; same adapter pattern.
4. Wire `LanguageModeService` on Open/Save As extension change.
5. Find UI (flyout or simple panel): query → select match via editor API.
6. Word wrap + font size commands bound to editor properties.

### Phase C details (design only now)

1. Toggle “Markdown Preview” when `LanguageMode == Markdown`.
2. Debounced render pipeline: source text → HTML → WebView2 `NavigateToString` or similar.
3. Preserve caret/selection in source pane when preview updates.

## Key Technical Decisions

See [research.md](research.md) for full rationale. Short form:

| Topic | Decision |
|-------|----------|
| Editor engine | Prefer **WinUIEdit** (Scintilla on WinUI); abstract via `ICodeEditor` |
| Avoid | ScintillaNET + HWND interop in pure WinUI |
| Language detection | File extension map (see contracts) |
| Encoding | UTF-8 write; detect UTF-8 BOM on read; other encodings best-effort later |
| Architecture | Services + adapter; no full MVVM framework required for MVP |
| Solution | Stay in `CsTextEditor`; no CsWinRTApp coupling yet |

## Complexity Tracking

No constitution violations requiring justification.

| Risk | Mitigation |
|------|------------|
| WinUIEdit not production-ready | Spike early; fallback control; keep `ICodeEditor` |
| Large files | Stream/read as string with size guard; show error if over soft limit (e.g. 20 MB) if needed |
| WASDK version mismatch with NuGet | Pin compatible package versions during spike |

## Next Command

`/speckit-tasks` — break this plan into dependency-ordered tasks.md.
