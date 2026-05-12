import Foundation

enum AppLanguage: String, CaseIterable, Identifiable {
    case english = "en"
    case simplifiedChinese = "zh-Hans"
    case traditionalChinese = "zh-Hant"

    var id: String { rawValue }

    var localeIdentifier: String { rawValue }

    func localizedName(in language: AppLanguage) -> String {
        switch (self, language) {
        case (.english, .english): return "English"
        case (.english, .simplifiedChinese): return "英语"
        case (.english, .traditionalChinese): return "英語"
        case (.simplifiedChinese, .english): return "Simplified Chinese"
        case (.simplifiedChinese, .simplifiedChinese): return "简体中文"
        case (.simplifiedChinese, .traditionalChinese): return "簡體中文"
        case (.traditionalChinese, .english): return "Traditional Chinese"
        case (.traditionalChinese, .simplifiedChinese): return "繁体中文"
        case (.traditionalChinese, .traditionalChinese): return "繁體中文"
        }
    }
}

enum AppText {
    case settings
    case settingsHelp
    case languageSettingsTitle
    case languageSettingsDescription
    case appLanguageLabel
    case appLanguageDescription
    case save
    case saveSuccess
    case back
    case forward
    case upLevel
    case returnToDirectory
    case newFolder
    case newTextFile
    case sortAscendingHelp
    case sortDescendingHelp
    case showHiddenFiles
    case hideHiddenFiles
    case showExcludedFiles
    case hideExcludedFiles
    case viewMode
    case switchViewMode
    case chooseFolder
    case open
    case bookmarkInvalidDescription
    case remove
    case cancel
    case create
    case folderName
    case fileNameOptionalExtension
    case location
    case addFolder
    case clickPlusToAddFolder
    case openFolderFromSidebar
    case folderIsEmpty
    case rename
    case delete
    case confirmDelete
    case changeExtension
    case confirmChangeExtension
    case extensionChangeWarning
    case emptyFolder
    case unableToReadFile
    case unableToLoadImage
    case noDirectorySelected
    case nameCannotBeEmpty
    case nameContainsIllegalCharacters
    case invalidName
    case nameAlreadyExists
    case newFolderDefaultName
    case newFileDefaultName
}

@MainActor
final class AppLanguageStore: ObservableObject {
    private static let storageKey = "kepler.app.language"

    @Published private(set) var current: AppLanguage

    init() {
        let savedValue = UserDefaults.standard.string(forKey: Self.storageKey)
        let resolved = AppLanguage(rawValue: savedValue ?? "") ?? .simplifiedChinese
        current = resolved
        print("[AppLanguage] init: savedValue=\(savedValue ?? "nil") → current=\(resolved.rawValue)")
    }

    func apply(_ language: AppLanguage) {
        guard language != current else {
            print("[AppLanguage] apply: skipped (already \(current.rawValue))")
            return
        }
        print("[AppLanguage] apply: \(current.rawValue) → \(language.rawValue)")
        // Write to UserDefaults FIRST so any re-initialization reads the correct value
        UserDefaults.standard.set(language.rawValue, forKey: Self.storageKey)
        current = language
    }

    func text(_ key: AppText) -> String {
        switch current {
        case .english:
            switch key {
            case .settings: return "Settings"
            case .settingsHelp: return "Open settings"
            case .languageSettingsTitle: return "Language Settings"
            case .languageSettingsDescription: return "Choose the display language for the app. Changes apply immediately after saving."
            case .appLanguageLabel: return "App Language"
            case .appLanguageDescription: return "English, Simplified Chinese, and Traditional Chinese are supported."
            case .save: return "Save"
            case .saveSuccess: return "Language updated"
            case .back: return "Back"
            case .forward: return "Forward"
            case .upLevel: return "Up"
            case .returnToDirectory: return "Back to directory"
            case .newFolder: return "New Folder"
            case .newTextFile: return "New Text File"
            case .sortAscendingHelp: return "Ascending order (click to switch to descending)"
            case .sortDescendingHelp: return "Descending order (click to switch to ascending)"
            case .showHiddenFiles: return "Hidden files shown"
            case .hideHiddenFiles: return "Hidden files hidden"
            case .showExcludedFiles: return "Excluded files shown"
            case .hideExcludedFiles: return "Excluded files hidden"
            case .viewMode: return "View Mode"
            case .switchViewMode: return "Switch view mode"
            case .chooseFolder: return "Choose a folder"
            case .open: return "Open"
            case .bookmarkInvalidDescription: return "The bookmark is no longer valid, possibly because the folder was moved or deleted. Please add it again."
            case .remove: return "Remove"
            case .cancel: return "Cancel"
            case .create: return "Create"
            case .folderName: return "Folder name"
            case .fileNameOptionalExtension: return "File name (extension optional)"
            case .location: return "Locations"
            case .addFolder: return "Add folder"
            case .clickPlusToAddFolder: return "Click + to add a folder"
            case .openFolderFromSidebar: return "Click + on the left to add a folder"
            case .folderIsEmpty: return "This folder is empty"
            case .rename: return "Rename"
            case .delete: return "Delete"
            case .confirmDelete: return "Confirm Delete"
            case .changeExtension: return "Change Extension"
            case .confirmChangeExtension: return "Confirm Change"
            case .extensionChangeWarning: return "Changing the file extension may prevent the file from opening correctly. Continue?"
            case .emptyFolder: return "Empty folder"
            case .unableToReadFile: return "Unable to read file contents"
            case .unableToLoadImage: return "Unable to load image"
            case .noDirectorySelected: return "No directory selected"
            case .nameCannotBeEmpty: return "Name cannot be empty"
            case .nameContainsIllegalCharacters: return "Name contains illegal characters"
            case .invalidName: return "Invalid name"
            case .nameAlreadyExists: return "That name already exists"
            case .newFolderDefaultName: return "New Folder"
            case .newFileDefaultName: return "New File"
            }
        case .simplifiedChinese:
            switch key {
            case .settings: return "设置"
            case .settingsHelp: return "打开设置"
            case .languageSettingsTitle: return "语言设置"
            case .languageSettingsDescription: return "选择应用显示语言。保存后立即生效。"
            case .appLanguageLabel: return "应用语言"
            case .appLanguageDescription: return "支持英语、简体中文、繁体中文。"
            case .save: return "保存"
            case .saveSuccess: return "语言已更新"
            case .back: return "后退"
            case .forward: return "前进"
            case .upLevel: return "上级目录"
            case .returnToDirectory: return "返回目录"
            case .newFolder: return "新建文件夹"
            case .newTextFile: return "新建文本文件"
            case .sortAscendingHelp: return "升序（点击切换降序）"
            case .sortDescendingHelp: return "降序（点击切换升序）"
            case .showHiddenFiles: return "已显示隐藏文件"
            case .hideHiddenFiles: return "已隐藏隐藏文件"
            case .showExcludedFiles: return "已显示排除文件"
            case .hideExcludedFiles: return "已隐藏排除文件"
            case .viewMode: return "视图模式"
            case .switchViewMode: return "切换视图模式"
            case .chooseFolder: return "请选择一个文件夹"
            case .open: return "打开"
            case .bookmarkInvalidDescription: return "书签已失效，可能是因为文件夹被移动或删除。请重新添加该目录。"
            case .remove: return "移除"
            case .cancel: return "取消"
            case .create: return "创建"
            case .folderName: return "文件夹名称"
            case .fileNameOptionalExtension: return "文件名（可含扩展名）"
            case .location: return "位置"
            case .addFolder: return "添加文件夹"
            case .clickPlusToAddFolder: return "点击 + 添加文件夹"
            case .openFolderFromSidebar: return "请在左侧点击“添加文件夹”"
            case .folderIsEmpty: return "该文件夹为空"
            case .rename: return "重命名"
            case .delete: return "删除"
            case .confirmDelete: return "确认删除"
            case .changeExtension: return "修改扩展名"
            case .confirmChangeExtension: return "确认修改"
            case .extensionChangeWarning: return "修改文件扩展名可能导致文件无法正常打开，确定要继续吗？"
            case .emptyFolder: return "空文件夹"
            case .unableToReadFile: return "无法读取文件内容"
            case .unableToLoadImage: return "无法加载图片"
            case .noDirectorySelected: return "未选择目录"
            case .nameCannotBeEmpty: return "名称不能为空"
            case .nameContainsIllegalCharacters: return "名称包含非法字符"
            case .invalidName: return "名称不合法"
            case .nameAlreadyExists: return "该名称已存在"
            case .newFolderDefaultName: return "新建文件夹"
            case .newFileDefaultName: return "新建文件"
            }
        case .traditionalChinese:
            switch key {
            case .settings: return "設定"
            case .settingsHelp: return "開啟設定"
            case .languageSettingsTitle: return "語言設定"
            case .languageSettingsDescription: return "選擇應用顯示語言。儲存後立即生效。"
            case .appLanguageLabel: return "應用語言"
            case .appLanguageDescription: return "支援英語、簡體中文、繁體中文。"
            case .save: return "儲存"
            case .saveSuccess: return "語言已更新"
            case .back: return "返回"
            case .forward: return "前進"
            case .upLevel: return "上層目錄"
            case .returnToDirectory: return "返回目錄"
            case .newFolder: return "新增資料夾"
            case .newTextFile: return "新增文字檔"
            case .sortAscendingHelp: return "升冪排序（點擊切換為降冪）"
            case .sortDescendingHelp: return "降冪排序（點擊切換為升冪）"
            case .showHiddenFiles: return "已顯示隱藏檔案"
            case .hideHiddenFiles: return "已隱藏隱藏檔案"
            case .showExcludedFiles: return "已顯示排除檔案"
            case .hideExcludedFiles: return "已隱藏排除檔案"
            case .viewMode: return "檢視模式"
            case .switchViewMode: return "切換檢視模式"
            case .chooseFolder: return "請選擇一個資料夾"
            case .open: return "開啟"
            case .bookmarkInvalidDescription: return "書籤已失效，可能因資料夾已被移動或刪除。請重新加入該目錄。"
            case .remove: return "移除"
            case .cancel: return "取消"
            case .create: return "建立"
            case .folderName: return "資料夾名稱"
            case .fileNameOptionalExtension: return "檔名（可包含副檔名）"
            case .location: return "位置"
            case .addFolder: return "加入資料夾"
            case .clickPlusToAddFolder: return "點擊 + 加入資料夾"
            case .openFolderFromSidebar: return "請在左側點擊「加入資料夾」"
            case .folderIsEmpty: return "此資料夾為空"
            case .rename: return "重新命名"
            case .delete: return "刪除"
            case .confirmDelete: return "確認刪除"
            case .changeExtension: return "修改副檔名"
            case .confirmChangeExtension: return "確認修改"
            case .extensionChangeWarning: return "修改檔案副檔名可能導致檔案無法正常開啟，確定要繼續嗎？"
            case .emptyFolder: return "空資料夾"
            case .unableToReadFile: return "無法讀取檔案內容"
            case .unableToLoadImage: return "無法載入圖片"
            case .noDirectorySelected: return "未選擇目錄"
            case .nameCannotBeEmpty: return "名稱不能為空"
            case .nameContainsIllegalCharacters: return "名稱包含非法字元"
            case .invalidName: return "名稱不合法"
            case .nameAlreadyExists: return "該名稱已存在"
            case .newFolderDefaultName: return "新增資料夾"
            case .newFileDefaultName: return "新增檔案"
            }
        }
    }

    func inaccessibleFolderTitle(_ name: String) -> String {
        switch current {
        case .english:
            return "Cannot Access \"\(name)\""
        case .simplifiedChinese:
            return "无法访问 \"\(name)\""
        case .traditionalChinese:
            return "無法存取 \"\(name)\""
        }
    }

    func deletePrompt(_ name: String) -> String {
        switch current {
        case .english:
            return "Move \(name) to the Trash?"
        case .simplifiedChinese:
            return "确定要将 \(name) 移到废纸篓吗？"
        case .traditionalChinese:
            return "確定要將 \(name) 移到垃圾桶嗎？"
        }
    }

    func fileCreationSummary(_ name: String) -> String {
        switch current {
        case .english:
            return "Will create as: \(name)"
        case .simplifiedChinese:
            return "将创建为：\(name)"
        case .traditionalChinese:
            return "將建立為：\(name)"
        }
    }
}