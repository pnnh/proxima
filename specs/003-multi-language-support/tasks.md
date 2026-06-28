# Tasks: Multi-Language Support

**Input**: Design documents from `specs/003-multi-language-support/`

**Prerequisites**: plan.md (required), spec.md (required), research.md, data-model.md, quickstart.md

**Tests**: Not requested — no test tasks included.

**Organization**: Tasks grouped by user story for independent implementation and testing.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependencies)
- **[Story]**: Which user story this task belongs to (e.g., US1, US2, US3)
- All paths relative to repository root

---

## Phase 1: Foundational (Localization Infrastructure)

**Purpose**: Create the resource file structure and localization helper — blocks all user stories

**⚠️ CRITICAL**: No user story work can begin until this phase is complete

- [x] T001 Create the English (default) resource file at `windows/CsWinRTApp/Strings/en-US/Resources.resw` — include ALL localization keys from data-model.md (both x:Uid XAML keys and code-behind keys). This is the master resource file; all other languages will mirror its key set. Include keys for: MainPage toolbar buttons/tooltips, column headers, status messages, file type labels, delete dialog text, Settings page labels, language selector labels, PreviewPage buttons, ModelTestPage labels/buttons/status messages, App error dialog text
- [x] T002 [P] Create `windows/CsWinRTApp/Strings/es-ES/Resources.resw` with Spanish translations for all keys from T001
- [x] T003 [P] Create `windows/CsWinRTApp/Strings/de-DE/Resources.resw` with German translations for all keys from T001
- [x] T004 [P] Create `windows/CsWinRTApp/Strings/fr-FR/Resources.resw` with French translations for all keys from T001
- [x] T005 [P] Create `windows/CsWinRTApp/Strings/pt-PT/Resources.resw` with Portuguese translations for all keys from T001
- [x] T006 [P] Create `windows/CsWinRTApp/Strings/ja-JP/Resources.resw` with Japanese translations for all keys from T001
- [x] T007 [P] Create `windows/CsWinRTApp/Strings/zh-CN/Resources.resw` with Simplified Chinese translations for all keys from T001 (these should match the existing hardcoded Chinese strings)
- [x] T008 [P] Create `windows/CsWinRTApp/Strings/zh-TW/Resources.resw` with Traditional Chinese translations for all keys from T001
- [x] T009 Create `LocalizationHelper` static class at `windows/CsWinRTApp/Helpers/LocalizationHelper.cs` — implement `GetString(string key)` method using `ResourceLoader.GetForViewIndependentUse().GetString(key)`. Return the key itself as fallback if resource not found (prevents blank text). Add `GetFormattedString(string key, params object[] args)` that calls `string.Format(GetString(key), args)` for parameterized strings like "已删除: {0}"

**Checkpoint**: 8 resource files exist with all translated strings. LocalizationHelper can load strings from resources.

---

## Phase 2: User Story 1 — Language Selector on Settings Page (Priority: P1) 🎯 MVP

**Goal**: Display a language dropdown on Settings page with 8 languages, pre-selecting the current language

**Independent Test**: Open Settings → dropdown visible with 8 languages → current language pre-selected

### Implementation for User Story 1

- [x] T010 [US1] Add language dropdown section to `windows/CsWinRTApp/Pages/SettingsPage.xaml` — add a "Language" label (using x:Uid) and a `ComboBox x:Name="LanguageComboBox"` before the Developer Tools section. Populate with 8 `ComboBoxItem` entries, each with `Tag` set to the BCP-47 code and `Content` set to the native language name (English, Español, Deutsch, Français, Português, 日本語, 简体中文, 繁體中文). Add a save button or handle `SelectionChanged`
- [x] T011 [US1] Implement language selection logic in `windows/CsWinRTApp/Pages/SettingsPage.xaml.cs` — on page load, read `AppLanguage` from `ApplicationData.Current.LocalSettings` and pre-select the matching ComboBoxItem (default to English if empty/invalid). On selection change, save the new BCP-47 tag to `LocalSettings`

**Checkpoint**: Settings page shows language dropdown. User can select a language and the preference is saved.

---

## Phase 3: User Story 2 — Language Persistence Across Sessions (Priority: P1)

**Goal**: Saved language preference applies on next app startup

**Independent Test**: Select language → save → restart → app text is in selected language

### Implementation for User Story 2

- [x] T012 [US2] Apply saved language on startup in `windows/CsWinRTApp/App.xaml.cs` — in the constructor or `OnLaunched` (before creating MainWindow), read `AppLanguage` from `LocalSettings`. If non-empty and valid, set `Windows.Globalization.ApplicationLanguages.PrimaryLanguageOverride` to the saved value. If empty or invalid, leave as default (English fallback)
- [x] T013 [US2] Add restart prompt after language change in `windows/CsWinRTApp/Pages/SettingsPage.xaml.cs` — after saving the new language to LocalSettings, show a `ContentDialog` with title (from resources: "Language_RestartTitle"), message ("Language_RestartRequired"), PrimaryButton "Restart Now" ("Language_RestartNow"), CloseButton "Later" ("Language_RestartLater"). If user clicks Primary, call `AppInstance.Restart("")` to relaunch the app

**Checkpoint**: Language persists across restarts. User gets restart prompt after changing language. App launches in the saved language.

---

## Phase 4: User Story 3 — Localized Application Text (Priority: P1)

**Goal**: Replace all hardcoded Chinese strings with localized resource lookups

**Independent Test**: Switch to each language → all buttons, labels, tooltips, dialogs show correct translations

### Implementation for User Story 3

- [x] T014 [P] [US3] Replace hardcoded Chinese strings in `windows/CsWinRTApp/Pages/MainPage.xaml` with `x:Uid` bindings — add x:Uid to: BackButton, UpButton, SelectDirButton, GridViewButton tooltip, ListViewButton tooltip, ShowHiddenFilesButton tooltip, ShowExcludedFilesButton tooltip, FileBrowserTitle, FolderHistoryTitle, SettingsButton tooltip, column header TextBlocks (名称/修改时间/类型), DeleteMenuItem, StatusBarText. Remove the hardcoded `Text=` / `Content=` / `ToolTipService.ToolTip=` values (x:Uid replaces them automatically)
- [x] T015 [P] [US3] Replace hardcoded Chinese strings in `windows/CsWinRTApp/Pages/SettingsPage.xaml` with `x:Uid` bindings — add x:Uid to: BackButton, SettingsTitle, DevToolsHeader, TestModelButton, LanguageLabel, SaveLanguageButton (if added)
- [x] T016 [P] [US3] Replace hardcoded Chinese strings in `windows/CsWinRTApp/Pages/PreviewPage.xaml` with `x:Uid` bindings — add x:Uid to: BackButton, FitWindowButton, ActualSizeButton
- [x] T017 [P] [US3] Replace hardcoded Chinese strings in `windows/CsWinRTApp/Pages/ModelTestPage.xaml` with `x:Uid` bindings — add x:Uid to: BackButton, ModelTestTitle, StatusLabel, ConnectButton, ModelLabel, ModelComboBox placeholder, RefreshButton, AutoLoadHint, PromptLabel, PromptTextBox placeholder, DefaultPrompt, SendButton, StopButton, ResultLabel, ResultPlaceholder
- [x] T018 [US3] Replace hardcoded Chinese strings in `windows/CsWinRTApp/Pages/MainPage.xaml.cs` with `LocalizationHelper.GetString()` / `GetFormattedString()` calls — replace: "就绪" → `GetString("Status_Ready")`, "选中: ..." → `GetFormattedString("Status_Selected", path)`, "当前位置: ..." → `GetFormattedString("Status_CurrentLocation", dir)`, "已删除: ..." → `GetFormattedString("Status_Deleted", name)`, "文件夹" → `GetString("FileType_Folder")`, "文件" → `GetString("FileType_File")`, delete confirmation dialog strings, error dialog strings, "文件不存在" error message
- [x] T019 [P] [US3] Replace hardcoded Chinese strings in `windows/CsWinRTApp/Pages/ModelTestPage.xaml.cs` with `LocalizationHelper.GetString()` calls — replace: connection status strings ("未连接", "连接", "连接中…", "已连接", "断开", "重试"), error strings ("推理失败", "服务器未找到模型"), button labels ("发送", "生成中…"), "默认" label, "连接后将自动加载模型列表", dialog button text ("确定")
- [x] T020 [P] [US3] Replace hardcoded Chinese strings in `windows/CsWinRTApp/App.xaml.cs` with `LocalizationHelper.GetString()` calls — replace: "程序错误" → `GetString("Error_AppCrash")`, "确定" → `GetString("OK_Button")`

**Checkpoint**: All hardcoded Chinese text replaced with resource lookups. Switching language and restarting shows all text in the selected language.

---

## Phase 5: Polish & Cross-Cutting Concerns

**Purpose**: Edge cases and final validation

- [x] T021 Verify fallback behavior — test with an invalid `AppLanguage` value in LocalSettings to confirm English fallback. Test with a missing key in one .resw file to confirm key-name fallback in `LocalizationHelper`
- [x] T022 Run all `quickstart.md` validation scenarios (V-001 through V-008) — verify each language displays correct translations across all pages

---

## Dependencies & Execution Order

### Phase Dependencies

- **Foundational (Phase 1)**: No dependencies — start immediately
- **US1 (Phase 2)**: Depends on Phase 1 (resource files for dropdown labels)
- **US2 (Phase 3)**: Depends on US1 (language must be selectable to test persistence)
- **US3 (Phase 4)**: Depends on Phase 1 (resource files must exist) — can run parallel with US1/US2
- **Polish (Phase 5)**: Depends on all prior phases

### User Story Dependencies

- **US1 (P1)**: Depends on Phase 1 foundational only
- **US2 (P1)**: Depends on US1 (dropdown must exist for save/restart flow)
- **US3 (P1)**: Depends on Phase 1 only — independent of US1/US2 (but needs resource files)

### Within Each User Story

- Resource files before XAML x:Uid bindings
- XAML bindings before code-behind string replacements
- Helper class before code-behind usage

### Parallel Opportunities

- T002–T008 can all run in parallel (independent .resw files)
- T014–T017 can run in parallel (different XAML files)
- T018–T020 can run in parallel (different code-behind files)

---

## Implementation Strategy

### MVP First (US1 + US2 + a few strings)

1. Complete Phase 1: Foundational (T001–T009)
2. Complete Phase 2: US1 (T010–T011) — language dropdown works
3. Complete Phase 3: US2 (T012–T013) — restart applies language
4. **STOP and VALIDATE**: Select language → restart → verify resource system works
5. Then proceed to Phase 4: US3 — extract remaining strings

### Incremental Delivery

1. Foundational → 8 resource files + helper class ready
2. US1 → Language selector on Settings page
3. US2 → Persistence + restart flow
4. US3 → All hardcoded strings replaced
5. Polish → Edge cases, full validation

---

## Notes

- [P] tasks = different files, no dependencies
- [Story] label maps task to specific user story for traceability
- No test tasks generated — tests were not requested
- The `.csproj` already declares `SatelliteResourceLanguages` for all 8 locales — no csproj changes needed
- T001 is the largest task (~80 key-value pairs) — it defines the master set all other .resw files mirror
- T014–T020 are the most labor-intensive tasks (finding and replacing every hardcoded string)
