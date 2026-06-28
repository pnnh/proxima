# Research: Multi-Language Support

## R-001: Localization Mechanism in WinUI 3

**Decision**: Use the standard WinUI 3 `x:Uid` / `.resw` resource file system. XAML elements get `x:Uid="KeyName"` attributes that auto-bind to `Resources.resw` entries like `KeyName.Text`, `KeyName.Content`, `KeyName.ToolTipService.ToolTip`. Code-behind strings use `ResourceLoader.GetForViewIndependentUse()`.

**Rationale**: This is the official Microsoft-recommended approach for WinUI 3 / Windows App SDK apps. It integrates natively with the XAML resource pipeline, supports fallback, and works with the build system (`.resw` files are compiled into `.pri` resources). The project's `SatelliteResourceLanguages` in `.csproj` already declares all 8 locales.

**Alternatives considered**:
- Custom JSON/YAML resource files — no build-system integration, manual loading
- `.resx` files — designed for WPF/WinForms, not ideal for WinUI 3
- Third-party libraries (e.g., Multilingual App Toolkit) — unnecessary dependency for 8 languages

## R-002: Language Preference Persistence

**Decision**: Use `Windows.Storage.ApplicationData.Current.LocalSettings` with key `"AppLanguage"` storing the BCP-47 language tag (e.g., `"de-DE"`, `"zh-CN"`). Read on startup in `App.xaml.cs` before XAML loads.

**Rationale**: `LocalSettings` is the standard WinUI 3 / UWP mechanism for per-user settings. It persists across restarts, handles the packaged app lifecycle automatically, and requires no additional setup. Storing the BCP-47 tag directly maps to the `Windows.Globalization.ApplicationLanguages.PrimaryLanguageOverride` property.

**Alternatives considered**:
- SQLite (already used for folder history) — overkill for a single setting
- JSON config file — manual serialization, path management
- Registry — not accessible from MSIX packaged apps

## R-003: Applying Language at Startup

**Decision**: Set `Windows.Globalization.ApplicationLanguages.PrimaryLanguageOverride` to the saved language tag in `App.OnLaunched` (or constructor) before creating the main window. This causes the resource system to load the correct `.resw` file for all subsequent XAML parsing.

**Rationale**: `PrimaryLanguageOverride` is the official API for overriding the app's display language. Setting it before XAML initialization ensures all `x:Uid` bindings resolve to the correct language. The change takes effect on next app launch when set this way (consistent with our restart-required UX).

**Alternatives considered**:
- `ResourceContext.SetGlobalQualifierValue` — lower level, more complex
- Reloading pages at runtime — fragile, inconsistent state

## R-004: Code-Behind String Access

**Decision**: Create a static `LocalizationHelper` class with a `GetString(string key)` method that wraps `ResourceLoader.GetForViewIndependentUse().GetString(key)`. All code-behind hardcoded strings will be replaced with calls to this helper.

**Rationale**: Centralizes resource access, provides a single point for fallback logic, and keeps code-behind changes minimal (just replace string literals with `LocalizationHelper.GetString("KeyName")`).

## R-005: Restart Notification UX

**Decision**: After the user saves a language change, show a `ContentDialog` explaining that the app needs to restart. Include a "Restart Now" button that calls `AppInstance.Restart("")` (Windows App SDK API) and a "Later" button that just closes the dialog.

**Rationale**: `AppInstance.Restart` is the official Windows App SDK API for self-restart. It cleanly terminates and relaunches the app. The "Later" option lets users finish their current work.

## R-006: String Key Naming Convention

**Decision**: Use dot-separated namespace keys: `{Page}_{Element}_{Property}`. Example: `MainPage_BackButton.Content`, `MainPage_StatusReady.Text`, `Settings_LanguageLabel.Text`. For code-behind runtime strings, use plain keys: `Status_Ready`, `Delete_Confirm_Title`, `FileType_Folder`.

**Rationale**: Consistent naming prevents collisions across pages and makes it easy to find which page a string belongs to. The `.Property` suffix is required by the `x:Uid` system for XAML bindings.
