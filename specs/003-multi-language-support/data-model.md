# Data Model: Multi-Language Support

## No New Persistent Entities

This feature uses `LocalSettings` for a single key-value pair and `.resw` resource files (compiled at build time). No database entities.

## Settings State

### Language Preference (LocalSettings)

| Key | Type | Default | Description |
|-----|------|---------|-------------|
| `AppLanguage` | string | `""` (empty = system default → English fallback) | BCP-47 language tag (e.g., `"de-DE"`, `"zh-CN"`) |

### Supported Languages

| Display Name | BCP-47 Tag | .resw Directory |
|-------------|------------|-----------------|
| English | en-US | Strings/en-US/ |
| Español | es-ES | Strings/es-ES/ |
| Deutsch | de-DE | Strings/de-DE/ |
| Français | fr-FR | Strings/fr-FR/ |
| Português | pt-PT | Strings/pt-PT/ |
| 日本語 | ja-JP | Strings/ja-JP/ |
| 简体中文 | zh-CN | Strings/zh-CN/ |
| 繁體中文 | zh-TW | Strings/zh-TW/ |

## Resource File Structure (.resw)

Each `Resources.resw` file contains the same set of keys with translated values. Keys follow the naming convention from research.md R-006.

### XAML-bound keys (x:Uid pattern)

Format: `{x:Uid_value}.{PropertyName}` → `value`

Example entries for `en-US/Resources.resw`:
- `MainPage_BackButton.Content` → `Back`
- `MainPage_BackButton.ToolTipService.ToolTip` → `Go back`
- `MainPage_UpButton.Content` → `Up`
- `MainPage_SelectDir.Content` → `Select Folder`
- `MainPage_ColumnName.Text` → `Name`
- `MainPage_ColumnModified.Text` → `Modified`
- `MainPage_ColumnType.Text` → `Type`
- `MainPage_DeleteMenuItem.Text` → `Delete`
- `Settings_Title.Text` → `Settings`
- `Settings_LanguageLabel.Text` → `Language`

### Code-behind keys (ResourceLoader pattern)

Format: plain key → `value`

Example entries for `en-US/Resources.resw`:
- `Status_Ready` → `Ready`
- `Status_Selected` → `Selected: {0}`
- `Status_CurrentLocation` → `Current location: {0}`
- `Status_Deleted` → `Deleted: {0}`
- `FileType_Folder` → `Folder`
- `FileType_File` → `File`
- `Delete_Confirm_Title` → `Confirm Delete`
- `Delete_Confirm_Message` → `Move '{0}' to Recycle Bin?`
- `Delete_Button` → `Delete`
- `Cancel_Button` → `Cancel`
- `OK_Button` → `OK`
- `Error_Title` → `Error`
- `Error_FileNotFound` → `File not found: {0}`
- `Error_DeleteFailed` → `Cannot delete '{0}': {1}`
- `Language_RestartRequired` → `Language changed. Please restart the application for the change to take effect.`
- `Language_RestartTitle` → `Restart Required`
- `Language_RestartNow` → `Restart Now`
- `Language_RestartLater` → `Later`
