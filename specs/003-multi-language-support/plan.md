# Implementation Plan: Multi-Language Support

**Branch**: `003-multi-language-support` | **Date**: 2026-06-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/003-multi-language-support/spec.md`

## Summary

Add localization infrastructure to CsWinRTApp using WinUI 3's x:Uid / .resw resource system. Extract ~80 hardcoded Chinese strings across 5 XAML files and 4 code-behind files into resource files for 8 languages. Add a language selector dropdown to the Settings page with persistence via local settings.

## Technical Context

**Language/Version**: C# / .NET 10.0

**Primary Dependencies**: WinUI 3 (Windows App SDK 2.1.3), Windows.ApplicationModel.Resources (ResourceLoader), Windows.Storage.ApplicationData.Current.LocalSettings

**Storage**: LocalSettings (key-value, persisted per-user, no database needed)

**Testing**: Manual testing (no automated test project)

**Target Platform**: Windows 10/11 x64, minimum SDK 10.0.26100.0

**Project Type**: Desktop app (WinExe with MSIX packaging)

**Performance Goals**: Language loading adds zero perceptible delay to app startup

**Constraints**: Restart required for full language switch; no RTL languages

**Scale/Scope**: 5 XAML files, 4 code-behind files modified; 8 .resw resource files created; ~80 string keys

## Constitution Check

Constitution file is a template placeholder — no project-specific gates. Gate passes by default.

## Project Structure

### Documentation (this feature)

```text
specs/003-multi-language-support/
├── plan.md              # This file
├── research.md          # Phase 0 output
├── data-model.md        # Phase 1 output
├── quickstart.md        # Phase 1 output
└── tasks.md             # Phase 2 output (NOT created by /speckit-plan)
```

### Source Code (repository root)

```text
windows/CsWinRTApp/
├── Strings/
│   ├── en-US/Resources.resw       # English (default)
│   ├── es-ES/Resources.resw       # Spanish
│   ├── de-DE/Resources.resw       # German
│   ├── fr-FR/Resources.resw       # French
│   ├── pt-PT/Resources.resw       # Portuguese
│   ├── ja-JP/Resources.resw       # Japanese
│   ├── zh-CN/Resources.resw       # Simplified Chinese
│   └── zh-TW/Resources.resw       # Traditional Chinese
├── Helpers/
│   └── LocalizationHelper.cs      # Runtime string loader for code-behind strings
├── App.xaml.cs                     # Apply saved language on startup
├── Pages/
│   ├── MainPage.xaml               # x:Uid bindings replace hardcoded text
│   ├── MainPage.xaml.cs            # Use LocalizationHelper for runtime strings
│   ├── SettingsPage.xaml           # Add language dropdown
│   ├── SettingsPage.xaml.cs        # Language selection, save, restart prompt
│   ├── PreviewPage.xaml            # x:Uid bindings
│   └── ModelTestPage.xaml          # x:Uid bindings
│   └── ModelTestPage.xaml.cs       # Use LocalizationHelper for runtime strings
└── CsWinRTApp.csproj              # Already has SatelliteResourceLanguages configured
```

**Structure Decision**: Standard WinUI 3 localization structure with `Strings/{locale}/Resources.resw`. Single helper class for code-behind string access.

### Existing Chinese Strings Inventory

**XAML files** (~42 strings):
- MainPage.xaml: 17 strings (toolbar buttons, tooltips, column headers, status bar)
- SettingsPage.xaml: 5 strings (back button, title, developer tools)
- ModelTestPage.xaml: 16 strings (form labels, buttons, placeholders)
- PreviewPage.xaml: 3 strings (back button, zoom controls)

**Code-behind files** (~27 strings):
- MainPage.xaml.cs: 8 strings (status messages, dialog text, file type labels)
- ModelTestPage.xaml.cs: 14 strings (connection states, errors, button labels)
- App.xaml.cs: 2 strings (error dialog)
- SettingsPage.xaml.cs: 0 strings currently (will add language-related strings)

**Note**: The csproj already declares `SatelliteResourceLanguages` for all 8 locales.
