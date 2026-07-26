# WinUIEdit Spike Notes

**Date**: 2026-07-26  
**Package**: `WinUIEdit` `0.0.5-prerelease`  
**Project**: `windows/CsTextEditor` (`net8.0-windows10.0.19041.0`, Windows App SDK 2.3.1)

## Result: PASS (compile + package integrate)

| Criterion | Result |
|-----------|--------|
| NuGet restore for WinUI 3 / net8 | Pass (prerelease only; no stable) |
| Project builds Debug x64 with package | Pass |
| Adapter implements `ICodeEditor` | Pass — `WinUiEditEditorAdapter` |
| HighlightingLanguage mapping | Pass — via `LanguageModeService.ToWinUiEditHighlightKey` |
| TextBox fallback available | Pass — `PlainTextEditorAdapter` if control construction fails |

## Fallback evaluated

- `TextControlBox.WinUI.JuliusKirsch` 1.6.2 requires **net9.0-windows** — incompatible with this project's net8 TFM. Not adopted.

## Notes / risks

- Package is explicitly early WIP; API may break on upgrade.
- Runtime UI (Mica host, clipboard, large file) should be smoke-tested with F5 after deploy.
- Primary host is WinUIEdit; construction failures fall back to TextBox without highlighting.

## IME findings (2026-07-26)

- Continuous Chinese IME caused caret jumps / partial deletes when every `Modified` triggered full `GetText` + document sync (`ime-chinese-caret-corruption`).
- Mitigations applied: windowed `IMEInteraction` (value 0), coalesce Modified → TextChanged (~100 ms), debounce document buffer sync (~120 ms) in `MainWindow`, flush on Save/Close/preview only, safer `GetText` (no trailing NUL).
- A/B: `CSTEXTEDITOR_FORCE_TEXTBOX=1` forces `PlainTextEditorAdapter`.
- See `.specify/bugs/ime-chinese-caret-corruption/`.

## Decision

Use **WinUIEdit** as Phase B primary editor control behind `ICodeEditor`.
