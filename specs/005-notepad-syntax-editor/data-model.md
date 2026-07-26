# Data Model: Notepad-like Text Editor

In-memory model only (no database). Persistence is the user’s text file on disk.

## Entities

### TextDocument

Represents the single open document in the window.

| Field | Type | Required | Description |
|-------|------|----------|-------------|
| `FilePath` | `string?` | No | Full path when associated with a saved file; `null` for untitled |
| `DisplayName` | `string` | Yes | File name or `"Untitled"` |
| `Content` | `string` | Yes | Full text buffer (may be empty) |
| `IsDirty` | `bool` | Yes | `true` if content differs from last successful load/save |
| `LanguageMode` | `LanguageModeId` | Yes | Highlighting profile; default `plaintext` |
| `EncodingName` | `string` | Yes | Logical encoding for next save; MVP fixed `"utf-8"` |
| `HasBom` | `bool` | Yes | Whether last load saw UTF-8 BOM; optional for save policy |

**Invariants**:
- Exactly one `TextDocument` active per main window.
- `IsDirty` becomes `true` on user edits; `false` after successful Save/Save As or after loading a file / New when content matches baseline.
- Empty content is valid (`Content == ""`).

**Validation**:
- `FilePath`, when set, must be a well-formed filesystem path string (existence checked at I/O time).
- Soft size warning or reject optional (e.g. refuse load &gt; 20 MB with clear error) — implementation detail; does not change entity shape.

### LanguageMode

Lookup entity (static catalog, not user-edited).

| Field | Type | Description |
|-------|------|-------------|
| `Id` | `LanguageModeId` | Stable id: `plaintext`, `csharp`, `cpp`, `python`, `javascript`, `typescript`, `json`, `xml`, `html`, `markdown` |
| `DisplayName` | `string` | UI label if needed |
| `Extensions` | `string[]` | e.g. `.cs`, `.py`, `.md` |
| `EditorHighlightKey` | `string` | Value passed to control (e.g. WinUIEdit `HighlightingLanguage`) |

### EditorSession

Window-level session state (not persisted in MVP).

| Field | Type | Description |
|-------|------|-------------|
| `Document` | `TextDocument` | Active document |
| `WordWrap` | `bool` | Wrap long lines |
| `FontSize` | `double` | Editor font size (px or pt — pick one in impl) |
| `FindQuery` | `string` | Last find string |
| `FindLastIndex` | `int` | Cursor for find next/prev |
| `PreviewEnabled` | `bool` | Phase C only; default `false` |

### FindMatch (ephemeral)

| Field | Type | Description |
|-------|------|-------------|
| `Start` | `int` | UTF-16 index in `Content` |
| `Length` | `int` | Match length |

## Relationships

```text
EditorSession 1 ──owns── 1 TextDocument
TextDocument  * ──uses── 1 LanguageMode   (by LanguageModeId)
FindService   * ──reads── 1 TextDocument.Content → FindMatch
DocumentIO    * ──loads/saves── TextDocument ↔ disk file
ICodeEditor   * ──views/edits── TextDocument.Content
```

## State Transitions (document lifecycle)

```text
                  [New]
                    │
                    ▼
            ┌───────────────┐
            │  Untitled     │◄──────── Save As fail stays here
            │  Clean/Dirty  │
            └───────┬───────┘
         Open OK    │ Save As OK
              │     ▼
              │  ┌───────────────┐
              └─►│  Path-bound   │◄── Save OK (clear dirty)
                 │  Clean/Dirty  │
                 └───────────────┘
                        │
         New / Open / Close when Dirty → Confirm dialog
              Save → persist, then proceed
              Don't Save → proceed, discard
              Cancel → stay
```

### Dirty flag rules

| Event | IsDirty |
|-------|---------|
| New (after confirm) | `false` |
| Open success | `false` |
| User edit | `true` |
| Save / Save As success | `false` |
| Save failure | unchanged (`true` if was dirty) |

### Language mode rules

| Event | LanguageMode |
|-------|----------------|
| New | `plaintext` |
| Open / Save As | From extension map; else `plaintext` |
| Content-only edit | Unchanged |

## I/O result types (logical)

Not persisted entities; useful for service contracts:

| Result | Meaning |
|--------|---------|
| `LoadSuccess` | Document fields populated |
| `LoadCancelled` | User cancelled picker |
| `LoadFailed` | Path/permission/decode error; previous document untouched |
| `SaveSuccess` | Disk written; dirty cleared; path/name updated |
| `SaveCancelled` | User cancelled Save As |
| `SaveFailed` | Error shown; in-memory content retained |
