# Language Mode Contract

Maps file extensions to editor highlight modes (spec FR-010, FR-011).

## Rules

1. Extension comparison is **case-insensitive**.
2. Use the **last** extension segment (e.g. `file.min.js` → `.js`).
3. If no mapping → `plaintext` (no error).
4. Mode updates on **Open** and successful **Save As** when path changes.
5. Manual language override is out of scope for MVP.

## Extension map (MVP)

| LanguageModeId | Extensions | WinUIEdit-oriented highlight key (indicative) |
|----------------|------------|-----------------------------------------------|
| `plaintext` | `.txt`, (none) | `plaintext` / empty / off |
| `csharp` | `.cs`, `.csx` | `csharp` |
| `cpp` | `.c`, `.h`, `.cpp`, `.hpp`, `.cc`, `.hxx` | `cpp` |
| `python` | `.py`, `.pyw` | `python` |
| `javascript` | `.js`, `.mjs`, `.cjs` | `javascript` |
| `typescript` | `.ts`, `.tsx` | `typescript` or `javascript` if TS lexer unavailable |
| `json` | `.json`, `.jsonc` | `json` |
| `xml` | `.xml`, `.xaml`, `.csproj`, `.props`, `.targets` | `xml` |
| `html` | `.html`, `.htm` | `html` |
| `markdown` | `.md`, `.markdown` | `markdown` |

Indicative highlight keys must be verified during the WinUIEdit spike and adjusted to actual `HighlightingLanguage` values the control accepts. If a key is missing, fall back to the closest available lexer or `plaintext`.

## Highlighting quality bar (acceptance)

For each non-`plaintext` mode with a sample file:

- Keywords (or structural tags) are visually distinct from default text.
- Line or block comments are distinct (where the language has comments).
- String literals are distinct (where applicable).

Exact palette is theme-dependent (light/dark); no brand-specific colors required.

## Phase C note

`markdown` mode additionally gates the **Preview** command. Other modes ignore preview toggle.
