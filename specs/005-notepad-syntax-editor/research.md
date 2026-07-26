# Research: Notepad-like Text Editor with Syntax Highlighting

## R-001: Editor / syntax-highlighting control

**Decision**: Use an **`ICodeEditor` abstraction**. Primary Phase B implementation target is **WinUIEdit** (`CodeEditorControl`, NuGet package `WinUIEdit`) — a Scintilla/Lexilla port for WinUI 3. Phase A may use a WinUI `TextBox` adapter. Fallback Phase B control: **TextControlBox.WinUI.JuliusKirsch**.

**Rationale**:
- Spec requires multi-language syntax highlighting and a path to Markdown highlighting; stock `TextBox`/`RichEditBox` are insufficient for maintainable multi-lexer highlighting.
- User interest in “ScintillaKit-class” tooling maps cleanly to **WinUIEdit** (real Scintilla + Lexilla on WinUI 3, C# demos, `HighlightingLanguage` property, Scintilla API via `Editor`).
- WinUIEdit is available as NuGet for WinUI 3 and documents C# usage (`CsDemoWinUI3`).
- Direct **ScintillaNET** (WinForms) requires HWND hosting, which fights WinUI composition, DPI, and Mica chrome.
- Abstraction isolates document I/O and menus from control churn if WinUIEdit’s WIP status forces a pivot.

**Alternatives considered**:

| Option | Pros | Cons | Verdict |
|--------|------|------|---------|
| WinUI `TextBox` only | Zero deps, easy P1 | No real multi-language highlight | Phase A only |
| ScintillaNET + HWND | Mature lexers | WinForms interop pain in WinUI | Rejected |
| WinUIEdit | Scintilla quality on WinUI | Marked early WIP; API may break | **Primary B** |
| TextControlBox.WinUI | Pure WinUI NuGet, multi-lang highlight | Less Scintilla depth/ecosystem | **Fallback B** |
| Monaco in WebView2 | Excellent editor + MD preview | Heavy hybrid UI, packaging, focus/IME | Defer unless both natives fail |

**Spike criteria (must pass before committing WinUIEdit)**:
1. Control renders inside existing Mica `MainWindow`.
2. Set/get full document text; type, undo, clipboard work.
3. At least C#, Python, JSON, Markdown highlighting modes available or mappable.
4. Builds for the project’s target TFM / platforms (at least x64 Debug).
5. No hard crash on open of 1 MB file.

## R-002: Document lifecycle & file pickers

**Decision**: Implement classic single-document lifecycle with WinRT pickers (`FileOpenPicker` / `FileSavePicker`) or equivalent StorageFile APIs suitable for the packaged WinUI app. Track dirty state on any content change; block New/Open/Close with `ContentDialog` (Save / Don't Save / Cancel).

**Rationale**: Matches Notepad UX and FR-002/FR-005. Packaged WinUI apps already use this pattern elsewhere in the Windows ecosystem; no custom file browser needed.

**Alternatives considered**:
- Command-line path only — poor primary UX for Notepad-class app.
- Always multi-document tabs — out of scope (FR-016).

## R-003: Encoding

**Decision**:
- **Save (new files)**: UTF-8 without BOM by default (or with BOM if team prefers Windows Notepad compatibility — default **UTF-8 no BOM**, document choice in code comments).
- **Open**: Detect UTF-8 BOM; otherwise decode as UTF-8; on `DecoderFallback` failure show error dialog and abort load (do not replace current document).
- Advanced encodings (UTF-16, system ANSI) deferred unless needed later.

**Rationale**: Spec FR-013 emphasizes UTF-8; full charset UI is out of scope for MVP.

**Alternatives considered**:
- Always UTF-8 BOM — better for legacy Notepad on older Windows; slightly noisier for tools. Optional later toggle.
- Auto-detect via Ude/Mozilla — complexity not justified for v1.

## R-004: Language mode mapping

**Decision**: Map file extension (case-insensitive) to a closed set of language mode ids used by the editor control. Unknown → `plaintext`. Update mode on Open and Save As when extension changes.

**Rationale**: FR-010/FR-011; extension mapping is predictable and testable without content sniffing.

**Alternatives considered**:
- Content-based detection (shebang, heuristics) — useful later, not required.
- User-forced language menu — nice-to-have after MVP.

See [contracts/language-modes.md](contracts/language-modes.md).

## R-005: Find, wrap, font size

**Decision**:
- **Find**: App-owned UI (search box + Next/Previous); use editor selection APIs or `FindService` over string content + `ICodeEditor.Select(start, length)`.
- **Word wrap / font size**: Session-only properties on `ICodeEditor` (no persistence required for MVP).

**Rationale**: Spec US4; keeping Find logic in a small service allows unit testing match index math independent of control.

**Alternatives considered**:
- Rely solely on control’s built-in find chrome — acceptable if WinUIEdit exposes a good one; still keep Next/Previous commands for menu parity with Notepad.

## R-006: Markdown live preview (Phase C)

**Decision**: Defer implementation. Design approach: when language is Markdown, optional split pane; debounce (~300–500 ms) source changes; convert Markdown to HTML with a pure .NET library; display in **WebView2**. Sanitize or disable script in preview HTML.

**Rationale**: Spec marks US5/FR-015 as future; depends on stable editor host. WebView2 is the standard rich render surface on WinUI 3.

**Alternatives considered**:
- Markdown rendered to WinUI `RichTextBlock` — limited fidelity for tables/code fences.
- Monaco-only stack for both edit and preview — heavy for earlier phases.

## R-007: Architecture style

**Decision**: Lightweight **code-behind + services + editor adapter**. No mandatory CommunityToolkit MVVM / DI container for MVP.

**Rationale**: Single window, single document; YAGNI. Services stay unit-testable where pure. Matches project simplicity guidance.

**Alternatives considered**:
- Full MVVM + DI — better for large apps; overhead for Notepad MVP.
- Put all logic in MainWindow — hard to test language/IO helpers.

## R-008: Solution / integration scope

**Decision**: Implement only in `windows/CsTextEditor`. Keep project in `Gliese.slnx`. Do **not** wire CsWinRTApp “Open with” or preview host in this feature.

**Rationale**: Spec assumptions: standalone editor first.

**Alternatives considered**:
- Embed editor as UserControl in file manager — valuable later, expands scope and coupling.
