# Feature Specification: Multi-Language Support

**Feature Branch**: `003-multi-language-support`

**Created**: 2026-06-28

**Status**: Draft

**Input**: User description: "在CsWinRTApp项目（WinUI3项目）的设置页面增加多语言选择下拉框。支持英语、西班牙语、德语、法语、葡萄牙语、日语、简体中文、繁体中文。当用户选择相应语言（默认英语）并保存后，切换系统语言（保存配置，下次启动后仍然生效）。同时分析应用中已有的中文文案，将它们提取为多语言文案，并支持语言切换。"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Language Selector on Settings Page (Priority: P1)

The user opens the Settings page and sees a language dropdown. The dropdown lists all 8 supported languages with their native names (e.g., "English", "Español", "Deutsch", "Français", "Português", "日本語", "简体中文", "繁體中文"). The currently active language is pre-selected. The user selects a different language and saves the setting.

**Why this priority**: The language selector is the entry point for all localization functionality. Without it, users cannot change the language.

**Independent Test**: Open Settings page → dropdown visible with 8 languages → current language is pre-selected.

**Acceptance Scenarios**:

1. **Given** the user opens the Settings page, **When** the page loads, **Then** a language dropdown is visible with 8 language options displayed in their native script.
2. **Given** the dropdown is displayed, **When** the user views the options, **Then** the currently active language is pre-selected.
3. **Given** the user selects a new language, **When** the user saves the setting, **Then** the selection is persisted and the user is informed that a restart is required for the change to take full effect.

---

### User Story 2 - Language Persistence Across Sessions (Priority: P1)

After the user selects and saves a language, the preference is persisted. When the application is restarted, it launches in the saved language. All user-facing text throughout the application appears in the selected language.

**Why this priority**: Persistence is essential — without it, the language selection is useless since it would reset every session.

**Independent Test**: Select a language → save → restart app → verify all text appears in the chosen language.

**Acceptance Scenarios**:

1. **Given** the user selected "Deutsch" and saved, **When** the application restarts, **Then** the application launches with all user-facing text in German.
2. **Given** no language has ever been selected, **When** the application launches for the first time, **Then** the default language is English.
3. **Given** the user previously selected "日本語", **When** the user opens the Settings page after restart, **Then** the language dropdown shows "日本語" as the current selection, and all Settings page labels are in Japanese.

---

### User Story 3 - Localized Application Text (Priority: P1)

All existing hardcoded Chinese text in the application (buttons, labels, status messages, tooltips, dialog titles, menu items) is extracted into localizable resources and translated into all 8 supported languages. The application displays the correct translations based on the active language.

**Why this priority**: This is the core deliverable — without translated text, changing the language setting has no visible effect.

**Independent Test**: Switch to each of the 8 languages → verify all buttons, labels, tooltips, status messages, dialog text, and menu items display in the selected language.

**Acceptance Scenarios**:

1. **Given** the language is set to "Français", **When** the user navigates to the main page, **Then** all toolbar buttons, sidebar labels, status bar text, column headers, and tooltips appear in French.
2. **Given** the language is set to "简体中文", **When** the user right-clicks a file, **Then** the context menu items appear in Simplified Chinese.
3. **Given** the language is set to "English", **When** a delete confirmation dialog appears, **Then** the dialog title, message, and button labels are in English.
4. **Given** the application has dynamic status messages (e.g., "已删除: filename"), **When** the language is set to Spanish, **Then** these runtime messages appear in Spanish (e.g., "Eliminado: filename").

---

### Edge Cases

- What happens if the saved language setting is corrupted or refers to an unsupported language? The application should fall back to English (default language).
- What happens if a specific translation is missing for a particular string? The application should fall back to the English version of that string rather than showing a blank or a key name.
- What happens if the user changes language while the application is running? The setting should be saved, and the user should be notified that a restart is required for full effect.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Settings page MUST display a language selection dropdown with the following 8 languages: English, Español, Deutsch, Français, Português, 日本語, 简体中文, 繁體中文.
- **FR-002**: Each language option MUST be displayed in its own native script (e.g., "Deutsch" not "German").
- **FR-003**: The dropdown MUST pre-select the currently active language when the Settings page is opened.
- **FR-004**: The selected language MUST be persisted so it survives application restarts.
- **FR-005**: The default language MUST be English when no language has been explicitly selected.
- **FR-006**: On application startup, the application MUST load the persisted language preference and display all user-facing text in that language.
- **FR-007**: All existing hardcoded Chinese text in the application MUST be extracted into localizable resources (buttons, labels, tooltips, status bar text, dialog titles and messages, context menu items, column headers).
- **FR-008**: Translations MUST be provided for all 8 supported languages for every extracted string.
- **FR-009**: If a translation is missing for any string, the application MUST fall back to the English version of that string.
- **FR-010**: If the persisted language setting is invalid or corrupted, the application MUST fall back to English.
- **FR-011**: After saving a language change, the application MUST inform the user that a restart is needed for the change to take full effect.

### Key Entities

- **Language Preference**: The user's selected language, stored as a locale identifier (e.g., "en-US", "zh-CN", "ja-JP"). Persisted locally across sessions.
- **Localized String Resource**: A key-value pair where the key is a string identifier and the value is the translated text for a specific language.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of user-facing strings in the application are localized — zero hardcoded display text remains in the source code.
- **SC-002**: All 8 languages display correct translations for every user-facing string — verified by visual inspection in each language.
- **SC-003**: Language preference persists across application restarts in 100% of cases — no regression to default after restart.
- **SC-004**: The language selection workflow (open settings → select language → save → restart) can be completed in under 30 seconds.
- **SC-005**: Fallback to English works in 100% of cases where a translation is missing or the language setting is corrupted.

## Assumptions

- The application already has a Settings page where the language dropdown will be added.
- Language preference is stored locally on the user's machine (not synced across devices).
- The application requires a restart for the language change to take full effect (no hot-reload of language at runtime needed).
- Translations will be provided for all strings at implementation time — no deferred/phased translation rollout.
- Right-to-left (RTL) languages are out of scope — none of the 8 supported languages require RTL layout.
- The language setting affects only the application's UI text, not system-level or OS-level language settings.
