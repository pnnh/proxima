# Quickstart Validation: Multi-Language Support

## Prerequisites

- Windows 10/11 x64 with SDK 10.0.26100.0+
- .NET 10.0 SDK + Visual Studio 2022+ with WinUI 3 workload
- Project builds successfully

## Build & Run

```bash
msbuild windows/CsWinRTApp/CsWinRTApp.csproj /t:Build /p:Configuration=Debug /p:Platform=x64
```

Or open the solution in Visual Studio and press F5.

## Validation Scenarios

### V-001: Language Dropdown on Settings Page

1. Launch the app
2. Click the Settings button (gear icon)
3. **Expected**: A "Language" dropdown is visible showing "English" as the default selection
4. Click the dropdown
5. **Expected**: 8 language options visible, each in its native script

### V-002: Change Language to German

1. On Settings page, select "Deutsch" from the language dropdown
2. Save the setting
3. **Expected**: A dialog appears saying restart is required
4. Click "Restart Now" (or close and relaunch manually)
5. **Expected**: App launches with all text in German — toolbar buttons, tooltips, column headers, status bar, settings page title

### V-003: Change Language to Simplified Chinese

1. On Settings page (now in German), select "简体中文"
2. Save and restart
3. **Expected**: All text appears in Simplified Chinese — matching the original hardcoded text

### V-004: Change Language to Japanese

1. Select "日本語" and restart
2. **Expected**: All text in Japanese. Navigate through all pages:
   - MainPage: toolbar, sidebar, column headers, status bar
   - SettingsPage: title, language label, developer tools
   - Context menu: "削除" (delete)

### V-005: Default Language on Fresh Install

1. Clear the app's LocalSettings (uninstall/reinstall or clear app data)
2. Launch the app
3. **Expected**: App launches in English (default)

### V-006: Fallback on Corrupted Setting

1. Manually set `AppLanguage` to an invalid value (e.g., "xx-XX")
2. Launch the app
3. **Expected**: App falls back to English, no crash

### V-007: All 8 Languages Display Correctly

1. For each of the 8 languages:
   a. Select the language, restart
   b. Navigate to MainPage → verify toolbar, column headers, tooltips
   c. Navigate to Settings → verify title, language label
   d. Right-click a file → verify context menu text
   e. Delete a file → verify confirmation dialog text
2. **Expected**: All text appears correctly in each language with no missing translations (no raw keys visible)

### V-008: Language Persists Across Sessions

1. Select "Français", restart
2. Close the app completely
3. Reopen the app
4. **Expected**: App still in French, Settings dropdown shows "Français" selected
