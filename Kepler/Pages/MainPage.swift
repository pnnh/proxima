import AppKit
import SwiftData
import SwiftUI

// Pure SwiftUI spinner — avoids NSProgressIndicator's Auto Layout constraint warnings
private struct SpinnerView: View {
    @State private var angle: Double = 0
    var body: some View {
        Circle()
            .trim(from: 0.15, to: 1)
            .stroke(Color.secondary.opacity(0.6), style: StrokeStyle(lineWidth: 2, lineCap: .round))
            .rotationEffect(.degrees(angle))
            .onAppear { withAnimation(.linear(duration: 0.8).repeatForever(autoreverses: false)) { angle = 360 } }
    }
}

// MARK: - Models

struct FileItem: Identifiable {
    let id = UUID()
    let url: URL
    let name: String
    let isDirectory: Bool
    let icon: NSImage
}

enum RightPanelState {
    case directory
    case textPreview(URL)
    case imagePreview(URL)
}

enum ViewMode { case grid, list }

// MARK: - File Type Sets (file-scope so all views can access)

let imageExtensions: Set<String> = [
    "jpg", "jpeg", "png", "gif", "bmp", "tiff", "tif",
    "heic", "heif", "webp", "ico", "svg"
]

let textExtensions: Set<String> = [
    "txt", "md", "markdown", "swift", "json", "yaml", "yml",
    "js", "ts", "tsx", "jsx", "py", "html", "htm", "css", "xml",
    "sh", "bash", "zsh", "c", "cpp", "cc", "h", "hpp",
    "java", "kt", "rb", "go", "rs", "toml", "ini", "cfg",
    "conf", "log", "csv", "sql", "env", "gitignore", "lock"
]

func fileKind(for url: URL) -> RightPanelState? {
    let ext = url.pathExtension.lowercased()
    if imageExtensions.contains(ext) { return .imagePreview(url) }
    if textExtensions.contains(ext)  { return .textPreview(url)  }
    return nil
}

let excludedNames: Set<String> = [
    "node_modules", ".git", ".svn", ".hg",
    "dist", "build", ".cache", ".next", ".nuxt",
    "target", ".gradle", ".idea", ".vscode",
    "__pycache__", ".pytest_cache", ".mypy_cache", ".ruff_cache",
    "vendor", "Pods", ".build", ".swiftpm",
    "DerivedData", "xcuserdata",
    ".turbo", ".parcel-cache", "coverage", ".nyc_output"
]

// MARK: - Main Page

struct PSMainPage: View {
    @Environment(\.modelContext) private var modelContext
    @EnvironmentObject var router: Router

    /// All saved folders loaded from SQLite, sorted by addition time.
    @Query(sort: \SavedFolder.addedAt) private var savedFolders: [SavedFolder]

    @State private var currentDirectory: URL? = nil
    @State private var fileItems: [FileItem] = []
    @State private var panelState: RightPanelState = .directory

    /// The PersistentIdentifier of the folder currently shown in the sidebar.
    @State private var selectedFolderID: PersistentIdentifier? = nil

    // Browser-style navigation history
    @State private var history: [URL] = []
    @State private var historyIndex: Int = -1
    @State private var viewMode: ViewMode = .grid
    @State private var showHiddenFiles: Bool = false
    @State private var showExcluded: Bool = false
    @State private var sortAscending: Bool = true
    @State private var showNewFolderSheet = false
    @State private var showNewFileSheet   = false

    /// The security-scoped root URL we are currently accessing.
    /// Must be stopped when switching roots or the app quits.
    @State private var accessedRootURL: URL? = nil

    /// Path of a newly inserted folder waiting for @Query to refresh
    /// so we can assign its PersistentIdentifier to selectedFolderID.
    @State private var pendingSelectPath: String? = nil

    private var canGoBack: Bool    { historyIndex > 0 }
    private var canGoForward: Bool { historyIndex < history.count - 1 }
    private var canGoUp: Bool {
        guard let cur = currentDirectory else { return false }
        return cur.deletingLastPathComponent().path != cur.path
    }

    private var statusPath: URL? {
        switch panelState {
        case .directory:             return currentDirectory
        case .textPreview(let url):  return url
        case .imagePreview(let url): return url
        }
    }

    private var existingFileNames: Set<String> { Set(fileItems.map { $0.name }) }

    var body: some View {
        VStack(spacing: 0) {
            TopToolbarView(
                panelState: panelState,
                canGoBack: canGoBack,
                canGoForward: canGoForward,
                canGoUp: canGoUp,
                viewMode: $viewMode,
                showHidden: $showHiddenFiles,
                showExcluded: $showExcluded,
                sortAscending: $sortAscending,
                hasCurrentDirectory: currentDirectory != nil,
                onBack: goBack,
                onForward: goForward,
                onUp: goUp,
                onReturnToDirectory: backToDirectory,
                onNewFolder: { showNewFolderSheet = true },
                onNewFile: { showNewFileSheet = true }
            )

            if case .directory = panelState {
                HSplitView {
                    SidebarView(
                        onOpenFolder: openFolder,
                        savedFolders: savedFolders,
                        selectedFolderID: selectedFolderID,
                        onSelectFolder: navigateToSavedFolder
                    )
                    .frame(minWidth: 200, idealWidth: 220, maxWidth: 280)

                    ContentAreaView(
                        fileItems: fileItems,
                        currentDirectory: currentDirectory,
                        viewMode: viewMode,
                        onNavigateInto: navigateInto,
                        onOpenFile: openFile,
                        onDelete: deleteItem,
                        onRename: renameItem
                    )
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            } else {
                rightPanel
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
            }

            StatusBarView(currentPath: statusPath)
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        // Release security-scoped access when the view goes away
        .onDisappear { accessedRootURL?.stopAccessingSecurityScopedResource() }
        // After a new SavedFolder is inserted, @Query refreshes and we sync the selection.
        .onChange(of: savedFolders) { _, folders in
            if let path = pendingSelectPath,
               let match = folders.first(where: { $0.path == path }) {
                selectedFolderID = match.id
                pendingSelectPath = nil
            }
        }
        .onChange(of: showHiddenFiles) { _, _ in if let d = currentDirectory { loadFiles(from: d) } }
        .onChange(of: showExcluded)    { _, _ in if let d = currentDirectory { loadFiles(from: d) } }
        .onChange(of: sortAscending)   { _, _ in if let d = currentDirectory { loadFiles(from: d) } }
        .sheet(isPresented: $showNewFolderSheet) {
            NewFolderSheet(existingNames: existingFileNames, onCreate: createFolder)
        }
        .sheet(isPresented: $showNewFileSheet) {
            NewFileSheet(existingNames: existingFileNames, onCreate: createTextFile)
        }
    }

    @ViewBuilder
    private var rightPanel: some View {
        switch panelState {
        case .directory:
            ContentAreaView(
                fileItems: fileItems,
                currentDirectory: currentDirectory,
                viewMode: viewMode,
                onNavigateInto: navigateInto,
                onOpenFile: openFile,
                onDelete: deleteItem,
                onRename: renameItem
            )
        case .textPreview(let url):
            TextFilePreviewView(url: url)
        case .imagePreview(let url):
            ImageFilePreviewView(url: url)
        }
    }

    // MARK: - Actions

    /// Opens a system folder picker, saves a security-scoped bookmark to SQLite,
    /// and navigates into the chosen directory.
    private func openFolder() {
        let panel = NSOpenPanel()
        panel.allowsMultipleSelection = false
        panel.canChooseDirectories   = true
        panel.canChooseFiles         = false
        panel.showsHiddenFiles       = false
        panel.message = "请选择一个文件夹"
        panel.prompt  = "打开"

        guard panel.runModal() == .OK, let url = panel.url else { return }

        // Create a security-scoped bookmark for persistence across restarts.
        guard let bookmarkData = try? url.bookmarkData(
            options: .withSecurityScope,
            includingResourceValuesForKeys: nil,
            relativeTo: nil
        ) else { return }

        // Insert only if not already stored (deduplicate by path).
        if let existing = savedFolders.first(where: { $0.path == url.path }) {
            // Already in the list — just update bookmark data in case it changed.
            existing.bookmarkData = bookmarkData
            selectedFolderID = existing.id
        } else {
            let folder = SavedFolder(
                displayName: url.lastPathComponent,
                path: url.path,
                bookmarkData: bookmarkData
            )
            modelContext.insert(folder)
            // SwiftData refreshes @Query asynchronously; sync the selection via
            // .onChange(of: savedFolders) below.
            pendingSelectPath = url.path
        }

        // The URL obtained from NSOpenPanel is already accessible this session.
        switchRootAccess(to: url, stopPrevious: true)
        navigateInto(url)
    }

    /// Resolves a saved bookmark and navigates into that directory.
    /// Handles stale bookmarks (file moved/renamed) by renewing them.
    private func navigateToSavedFolder(_ folder: SavedFolder) {
        var isStale = false
        guard let resolved = try? URL(
            resolvingBookmarkData: folder.bookmarkData,
            options: .withSecurityScope,
            relativeTo: nil,
            bookmarkDataIsStale: &isStale
        ) else {
            // Bookmark is unresolvable — notify the user or remove the entry.
            showBookmarkError(for: folder)
            return
        }

        // Renew a stale bookmark so future launches keep working.
        if isStale {
            if let renewed = try? resolved.bookmarkData(
                options: .withSecurityScope,
                includingResourceValuesForKeys: nil,
                relativeTo: nil
            ) {
                folder.bookmarkData = renewed
                folder.path         = resolved.path
                folder.displayName  = resolved.lastPathComponent
            }
        }

        selectedFolderID = folder.id
        switchRootAccess(to: resolved, stopPrevious: true)
        navigateInto(resolved)
    }

    /// Starts accessing `newURL` as a security-scoped resource and, optionally,
    /// stops access for the previously accessed root.
    private func switchRootAccess(to newURL: URL, stopPrevious: Bool) {
        if stopPrevious { accessedRootURL?.stopAccessingSecurityScopedResource() }
        _ = newURL.startAccessingSecurityScopedResource()
        accessedRootURL = newURL
    }

    private func showBookmarkError(for folder: SavedFolder) {
        let alert = NSAlert()
        alert.messageText     = "无法访问 \"\(folder.displayName)\""
        alert.informativeText = "书签已失效，可能是因为文件夹被移动或删除。请重新添加该目录。"
        alert.alertStyle      = .warning
        alert.addButton(withTitle: "移除")
        alert.addButton(withTitle: "取消")
        if alert.runModal() == .alertFirstButtonReturn {
            modelContext.delete(folder)
        }
    }

    private func navigateInto(_ url: URL) {
        if historyIndex < history.count - 1 {
            history = Array(history.prefix(historyIndex + 1))
        }
        history.append(url)
        historyIndex    = history.count - 1
        currentDirectory = url
        panelState      = .directory
        loadFiles(from: url)
    }

    private func goBack() {
        guard canGoBack else { return }
        historyIndex -= 1
        let url = history[historyIndex]
        currentDirectory = url
        panelState = .directory
        loadFiles(from: url)
    }

    private func goForward() {
        guard canGoForward else { return }
        historyIndex += 1
        let url = history[historyIndex]
        currentDirectory = url
        panelState = .directory
        loadFiles(from: url)
    }

    private func goUp() {
        guard let cur = currentDirectory, canGoUp else { return }
        navigateInto(cur.deletingLastPathComponent())
    }

    private func openFile(_ url: URL) {
        if let kind = fileKind(for: url) {
            panelState = kind
        } else {
            NSWorkspace.shared.open(url)
        }
    }

    private func backToDirectory() {
        panelState = .directory
    }

    private func loadFiles(from url: URL) {
        let fm = FileManager.default
        guard let contents = try? fm.contentsOfDirectory(
            at: url,
            includingPropertiesForKeys: [.isDirectoryKey],
            options: showHiddenFiles ? [] : .skipsHiddenFiles
        ) else {
            fileItems = []
            return
        }

        fileItems = contents.map { fileURL in
            let isDir = (try? fileURL.resourceValues(forKeys: [.isDirectoryKey]))?.isDirectory ?? false
            return FileItem(
                url: fileURL,
                name: fileURL.lastPathComponent,
                isDirectory: isDir,
                icon: NSWorkspace.shared.icon(forFile: fileURL.path)
            )
        }
        .filter { showExcluded ? true : !excludedNames.contains($0.name.lowercased()) }
        .sorted { a, b in
            if a.isDirectory != b.isDirectory { return a.isDirectory }
            let cmp = a.name.localizedCaseInsensitiveCompare(b.name)
            return sortAscending ? cmp == .orderedAscending : cmp == .orderedDescending
        }

        let imageURLs = fileItems
            .filter { !$0.isDirectory && imageExtensions.contains($0.url.pathExtension.lowercased()) }
            .map(\.url)
        ThumbnailService.shared.enqueue(contentsOf: imageURLs)
    }

    private func createFolder(named name: String) {
        guard let dir = currentDirectory else { return }
        try? FileManager.default.createDirectory(
            at: dir.appendingPathComponent(name), withIntermediateDirectories: false)
        loadFiles(from: dir)
    }

    private func createTextFile(named name: String) {
        guard let dir = currentDirectory else { return }
        FileManager.default.createFile(
            atPath: dir.appendingPathComponent(name).path, contents: nil)
        loadFiles(from: dir)
    }

    private func deleteItem(_ item: FileItem) {
        try? FileManager.default.trashItem(at: item.url, resultingItemURL: nil)
        if let d = currentDirectory { loadFiles(from: d) }
    }

    private func renameItem(_ item: FileItem, to newName: String) {
        let dest = item.url.deletingLastPathComponent().appendingPathComponent(newName)
        try? FileManager.default.moveItem(at: item.url, to: dest)
        if let d = currentDirectory { loadFiles(from: d) }
    }
}

// MARK: - Top Toolbar

struct TopToolbarView: View {
    let panelState: RightPanelState
    let canGoBack: Bool
    let canGoForward: Bool
    let canGoUp: Bool
    @Binding var viewMode: ViewMode
    @Binding var showHidden: Bool
    @Binding var showExcluded: Bool
    @Binding var sortAscending: Bool
    let hasCurrentDirectory: Bool
    let onBack: () -> Void
    let onForward: () -> Void
    let onUp: () -> Void
    let onReturnToDirectory: () -> Void
    let onNewFolder: () -> Void
    let onNewFile: () -> Void

    var body: some View {
        HStack(spacing: 2) {
            switch panelState {
            case .directory:
                // Back
                ToolbarButton(systemImage: "chevron.left", help: "后退", enabled: canGoBack, action: onBack)
                // Forward
                ToolbarButton(systemImage: "chevron.right", help: "前进", enabled: canGoForward, action: onForward)

                Divider().frame(height: 16).padding(.horizontal, 6)

                // Up
                ToolbarButton(systemImage: "arrow.up", help: "上级目录", enabled: canGoUp, action: onUp)

            case .textPreview, .imagePreview:
                // Only back button in preview mode
                ToolbarButton(systemImage: "chevron.left", help: "返回", enabled: true, action: onReturnToDirectory)
            }

            Spacer()

            if case .directory = panelState {
                ToolbarButton(systemImage: "folder.badge.plus", help: "新建文件夹", enabled: hasCurrentDirectory, action: onNewFolder)
                ToolbarButton(systemImage: "doc.badge.plus", help: "新建文本文件", enabled: hasCurrentDirectory, action: onNewFile)
                Divider().frame(height: 16).padding(.horizontal, 4)
                ToolbarToggleButton(systemImage: sortAscending ? "arrow.up" : "arrow.down", help: sortAscending ? "升序（点击切换降序）" : "降序（点击切换升序）", isActive: false) { sortAscending.toggle() }
                Divider().frame(height: 16).padding(.horizontal, 4)
                ToolbarToggleButton(systemImage: showHidden ? "eye" : "eye.slash", help: showHidden ? "已显示隐藏文件" : "已隐藏隐藏文件", isActive: showHidden) { showHidden.toggle() }
                ToolbarToggleButton(systemImage: "xmark.circle", help: showExcluded ? "已显示排除文件" : "已隐藏排除文件", isActive: showExcluded) { showExcluded.toggle() }
                Divider().frame(height: 16).padding(.horizontal, 4)
                ToolbarToggleButton(systemImage: "square.grid.2x2", help: "网格视图", isActive: viewMode == .grid) { viewMode = .grid }
                ToolbarToggleButton(systemImage: "list.bullet", help: "列表视图", isActive: viewMode == .list) { viewMode = .list }
            }
        }
        .padding(.horizontal, 10)
        .padding(.vertical, 6)
        .background(Color(NSColor.controlBackgroundColor))
        .overlay(alignment: .bottom) { Divider() }
    }
}

struct ToolbarButton: View {
    let systemImage: String
    let help: String
    let enabled: Bool
    let action: () -> Void

    var body: some View {
        Button(action: action) {
            Image(systemName: systemImage)
                .font(.system(size: 13, weight: .medium))
                .frame(width: 28, height: 28)
                .contentShape(Rectangle())
        }
        .buttonStyle(.plain)
        .disabled(!enabled)
        .opacity(enabled ? 1 : 0.35)
        .help(help)
    }
}

struct ToolbarToggleButton: View {
    let systemImage: String
    let help: String
    let isActive: Bool
    let action: () -> Void

    var body: some View {
        Button(action: action) {
            Image(systemName: systemImage)
                .font(.system(size: 13, weight: .medium))
                .frame(width: 28, height: 28)
                .contentShape(Rectangle())
        }
        .buttonStyle(.plain)
        .focusable(false)
        .opacity(isActive ? 1 : 0.4)
        .background(isActive ? Color.accentColor.opacity(0.12) : Color.clear,
                    in: RoundedRectangle(cornerRadius: 5))
        .help(help)
    }
}

// MARK: - New Folder / New File Sheets

private func uniqueName(base: String, existingNames: Set<String>) -> String {
    if !existingNames.contains(base) { return base }
    var i = 2
    while existingNames.contains("\(base) \(i)") { i += 1 }
    return "\(base) \(i)"
}

private func uniqueFileName(stem: String, ext: String, existingNames: Set<String>) -> String {
    let full = ext.isEmpty ? stem : "\(stem).\(ext)"
    if !existingNames.contains(full) { return full }
    var i = 2
    while true {
        let candidate = ext.isEmpty ? "\(stem) \(i)" : "\(stem) \(i).\(ext)"
        if !existingNames.contains(candidate) { return candidate }
        i += 1
    }
}

struct NewFolderSheet: View {
    let existingNames: Set<String>
    let onCreate: (String) -> Void
    @Environment(\.dismiss) private var dismiss
    @State private var name: String

    init(existingNames: Set<String>, onCreate: @escaping (String) -> Void) {
        self.existingNames = existingNames
        self.onCreate = onCreate
        _name = State(initialValue: uniqueName(base: "新建文件夹", existingNames: existingNames))
    }

    private var validationError: String? {
        let t = name.trimmingCharacters(in: .whitespaces)
        if t.isEmpty { return "名称不能为空" }
        if t.contains("/") || t.contains("\0") { return "名称包含非法字符" }
        if t == "." || t == ".." { return "名称不合法" }
        if existingNames.contains(t) { return "该名称已存在" }
        return nil
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 16) {
            Text("新建文件夹").font(.headline)
            VStack(alignment: .leading, spacing: 6) {
                TextField("文件夹名称", text: $name)
                    .textFieldStyle(.roundedBorder)
                    .onSubmit { confirm() }
                if let err = validationError {
                    Text(err).font(.caption).foregroundStyle(.red)
                }
            }
            HStack {
                Spacer()
                Button("取消") { dismiss() }
                    .keyboardShortcut(.cancelAction)
                Button("创建") { confirm() }
                    .keyboardShortcut(.defaultAction)
                    .disabled(validationError != nil)
            }
        }
        .padding(20)
        .frame(width: 320)
    }

    private func confirm() {
        guard validationError == nil else { return }
        onCreate(name.trimmingCharacters(in: .whitespaces))
        dismiss()
    }
}

struct NewFileSheet: View {
    let existingNames: Set<String>
    let onCreate: (String) -> Void
    @Environment(\.dismiss) private var dismiss
    @State private var name: String

    init(existingNames: Set<String>, onCreate: @escaping (String) -> Void) {
        self.existingNames = existingNames
        self.onCreate = onCreate
        _name = State(initialValue: uniqueFileName(stem: "新建文件", ext: "txt", existingNames: existingNames))
    }

    /// Final file name: appends .txt if no extension was typed
    private var finalName: String {
        let t = name.trimmingCharacters(in: .whitespaces)
        guard !t.isEmpty else { return t }
        return (t as NSString).pathExtension.isEmpty ? t + ".txt" : t
    }

    private var validationError: String? {
        let t = name.trimmingCharacters(in: .whitespaces)
        if t.isEmpty { return "名称不能为空" }
        if t.contains("/") || t.contains("\0") { return "名称包含非法字符" }
        if t == "." || t == ".." { return "名称不合法" }
        if existingNames.contains(finalName) { return "该名称已存在" }
        return nil
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 16) {
            Text("新建文本文件").font(.headline)
            VStack(alignment: .leading, spacing: 6) {
                TextField("文件名（可含扩展名）", text: $name)
                    .textFieldStyle(.roundedBorder)
                    .onSubmit { confirm() }
                if let err = validationError {
                    Text(err).font(.caption).foregroundStyle(.red)
                } else if !name.trimmingCharacters(in: .whitespaces).isEmpty {
                    Text("将创建为：\(finalName)")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
            }
            HStack {
                Spacer()
                Button("取消") { dismiss() }
                    .keyboardShortcut(.cancelAction)
                Button("创建") { confirm() }
                    .keyboardShortcut(.defaultAction)
                    .disabled(validationError != nil)
            }
        }
        .padding(20)
        .frame(width: 320)
    }

    private func confirm() {
        guard validationError == nil else { return }
        onCreate(finalName)
        dismiss()
    }
}

// MARK: - Sidebar

struct SidebarView: View {
    let onOpenFolder: () -> Void
    let savedFolders: [SavedFolder]
    let selectedFolderID: PersistentIdentifier?
    let onSelectFolder: (SavedFolder) -> Void

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            // ── Add folder button ─────────────────────────────────
            Button(action: onOpenFolder) {
                Label("打开文件夹", systemImage: "folder.badge.plus")
                    .frame(maxWidth: .infinity, alignment: .leading)
                    .padding(.horizontal, 12)
                    .padding(.vertical, 9)
            }
            .buttonStyle(.plain)
            .background(Color.accentColor.opacity(0.12))
            .cornerRadius(7)
            .padding(.horizontal, 10)
            .padding(.top, 12)

            // ── Saved locations list ──────────────────────────────
            if !savedFolders.isEmpty {
                Divider().padding(.vertical, 8)

                Text("位置")
                    .font(.caption)
                    .fontWeight(.semibold)
                    .foregroundStyle(.secondary)
                    .padding(.horizontal, 14)
                    .padding(.bottom, 2)

                ScrollView(.vertical, showsIndicators: false) {
                    VStack(spacing: 1) {
                        ForEach(savedFolders) { folder in
                            SidebarFolderRow(
                                folder: folder,
                                isSelected: folder.id == selectedFolderID
                            ) {
                                onSelectFolder(folder)
                            }
                        }
                    }
                    .padding(.horizontal, 8)
                    .padding(.bottom, 8)
                }
            }

            Spacer()
        }
        .background(Color(NSColor.controlBackgroundColor))
    }
}

// MARK: - Sidebar Folder Row

struct SidebarFolderRow: View {
    let folder: SavedFolder
    let isSelected: Bool
    let onTap: () -> Void

    @State private var isHovered = false

    var body: some View {
        HStack(spacing: 7) {
            Image(systemName: "folder.fill")
                .foregroundStyle(.yellow)
                .font(.system(size: 13))
            Text(folder.displayName)
                .font(.system(size: 12))
                .lineLimit(1)
                .truncationMode(.middle)
            Spacer()
        }
        .padding(.horizontal, 8)
        .padding(.vertical, 5)
        .background(
            RoundedRectangle(cornerRadius: 5)
                .fill(
                    isSelected
                        ? Color.accentColor.opacity(0.18)
                        : (isHovered ? Color.secondary.opacity(0.08) : Color.clear)
                )
        )
        .onHover { isHovered = $0 }
        .onTapGesture { onTap() }
    }
}

// MARK: - Content Area (Directory Grid)

struct ContentAreaView: View {
    let fileItems: [FileItem]
    let currentDirectory: URL?
    let viewMode: ViewMode
    let onNavigateInto: (URL) -> Void
    let onOpenFile: (URL) -> Void
    let onDelete: (FileItem) -> Void
    let onRename: (FileItem, String) -> Void

    let columns = [GridItem(.adaptive(minimum: 80, maximum: 110), spacing: 12)]

    var body: some View {
        Group {
            if fileItems.isEmpty {
                VStack(spacing: 12) {
                    Image(systemName: currentDirectory == nil ? "folder" : "folder.open")
                        .font(.system(size: 56))
                        .foregroundStyle(.secondary)
                    Text(currentDirectory == nil ? "请在左侧点击「打开文件夹」" : "该文件夹为空")
                        .font(.title3)
                        .foregroundStyle(.secondary)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            } else {
                switch viewMode {
                case .grid:
                    ScrollView {
                        LazyVGrid(columns: columns, spacing: 16) {
                            ForEach(fileItems) { item in
                                FileItemView(
                                    item: item,
                                    onNavigateInto: onNavigateInto,
                                    onOpenFile: onOpenFile,
                                    onDelete: onDelete,
                                    onRename: onRename
                                )
                            }
                        }
                        .padding(20)
                    }
                case .list:
                    FileTreeView(
                        fileItems: fileItems,
                        currentDirectory: currentDirectory,
                        onNavigateInto: onNavigateInto,
                        onOpenFile: onOpenFile,
                        onDelete: onDelete,
                        onRename: onRename
                    )
                }
            }
        }
        .background(Color(NSColor.windowBackgroundColor))
    }
}

// MARK: - File Item Cell

struct FileItemView: View {
    let item: FileItem
    let onNavigateInto: (URL) -> Void
    let onOpenFile: (URL) -> Void
    let onDelete: (FileItem) -> Void
    let onRename: (FileItem, String) -> Void

    @State private var thumbnail: NSImage? = nil
    @State private var isHovered = false
    @State private var isRenaming = false
    @State private var editingName = ""
    @State private var showDeleteConfirm = false
    @State private var pendingNewName: String? = nil
    @FocusState private var nameFocused: Bool

    private var isImage: Bool {
        imageExtensions.contains(item.url.pathExtension.lowercased())
    }

    var body: some View {
        VStack(spacing: 6) {
            ZStack {
                if let thumb = thumbnail {
                    Image(nsImage: thumb)
                        .resizable()
                        .scaledToFill()
                        .frame(width: 56, height: 56)
                        .clipShape(RoundedRectangle(cornerRadius: 4))
                } else if isImage {
                    ZStack {
                        RoundedRectangle(cornerRadius: 4)
                            .fill(Color.secondary.opacity(0.08))
                        SpinnerView()
                            .frame(width: 18, height: 18)
                    }
                    .frame(width: 56, height: 56)
                } else {
                    Image(nsImage: item.icon)
                        .resizable()
                        .scaledToFit()
                        .frame(width: 56, height: 56)
                }
            }
            .frame(width: 56, height: 56)

            if isRenaming {
                TextField("", text: $editingName)
                    .font(.caption)
                    .multilineTextAlignment(.center)
                    .frame(maxWidth: 90)
                    .focused($nameFocused)
                    .onSubmit { commitRename() }
                    .onAppear { nameFocused = true }
                    .onChange(of: nameFocused) { _, focused in
                        if !focused { isRenaming = false }
                    }
            } else {
                Text(item.name)
                    .font(.caption)
                    .lineLimit(1)
                    .truncationMode(.tail)
                    .multilineTextAlignment(.center)
                    .frame(maxWidth: 90)
                    .help(item.name)
            }
        }
        .padding(8)
        .background(isHovered ? Color.accentColor.opacity(0.12) : Color.clear,
                    in: RoundedRectangle(cornerRadius: 7))
        .onHover { isHovered = $0 }
        .onTapGesture(count: 2) {
            guard !isRenaming else { return }
            if item.isDirectory { onNavigateInto(item.url) } else { onOpenFile(item.url) }
        }
        .contextMenu {
            Button("重命名") { editingName = item.name; isRenaming = true }
            Divider()
            Button("删除", role: .destructive) { showDeleteConfirm = true }
        }
        .alert("确认删除", isPresented: $showDeleteConfirm) {
            Button("删除", role: .destructive) { onDelete(item) }
            Button("取消", role: .cancel) {}
        } message: {
            Text("确定要将 \(item.name) 移到废纸篓吗？")
        }
        .alert("修改扩展名", isPresented: Binding(
            get: { pendingNewName != nil },
            set: { if !$0 { pendingNewName = nil } }
        )) {
            Button("确认修改") {
                if let n = pendingNewName { onRename(item, n) }
                pendingNewName = nil
            }
            Button("取消", role: .cancel) { pendingNewName = nil }
        } message: {
            Text("修改文件扩展名可能导致文件无法正常打开，确定要继续吗？")
        }
        .onAppear {
            guard isImage else { return }
            thumbnail = ThumbnailService.shared.thumbnail(for: item.url)
        }
        .onReceive(
            NotificationCenter.default.publisher(for: .thumbnailReady)
                .filter { ($0.userInfo?[ThumbnailService.userInfoURLKey] as? URL) == item.url }
        ) { _ in
            thumbnail = ThumbnailService.shared.thumbnail(for: item.url)
        }
    }

    private func commitRename() {
        let newName = editingName.trimmingCharacters(in: .whitespaces)
        guard !newName.isEmpty, newName != item.name else { isRenaming = false; return }
        let oldExt = item.url.pathExtension.lowercased()
        let newExt = (newName as NSString).pathExtension.lowercased()
        if !item.isDirectory && !oldExt.isEmpty && oldExt != newExt {
            pendingNewName = newName
            isRenaming = false
        } else {
            onRename(item, newName)
            isRenaming = false
        }
    }
}

// MARK: - File Tree View

struct FileTreeView: View {
    let fileItems: [FileItem]
    let currentDirectory: URL?
    let onNavigateInto: (URL) -> Void
    let onOpenFile: (URL) -> Void
    let onDelete: (FileItem) -> Void
    let onRename: (FileItem, String) -> Void

    @State private var expandedPaths: Set<String> = []

    var body: some View {
        ScrollView {
            LazyVStack(spacing: 0) {
                ForEach(fileItems) { item in
                    FileTreeNode(
                        item: item,
                        level: 0,
                        expandedPaths: $expandedPaths,
                        onNavigateInto: onNavigateInto,
                        onOpenFile: onOpenFile,
                        onDelete: onDelete,
                        onRename: onRename
                    )
                    Divider().padding(.leading, 36)
                }
            }
            .padding(.vertical, 4)
        }
        .onChange(of: currentDirectory) { _, _ in
            expandedPaths = []
        }
    }
}

// MARK: - File Tree Node

struct FileTreeNode: View {
    let item: FileItem
    let level: Int
    @Binding var expandedPaths: Set<String>
    let onNavigateInto: (URL) -> Void
    let onOpenFile: (URL) -> Void
    let onDelete: (FileItem) -> Void
    let onRename: (FileItem, String) -> Void

    @State private var children: [FileItem] = []
    @State private var isHovered = false
    @State private var isRenaming = false
    @State private var editingName = ""
    @State private var showDeleteConfirm = false
    @State private var pendingNewName: String? = nil
    @FocusState private var nameFocused: Bool

    private var indentation: CGFloat { 8 + CGFloat(level) * 20 }
    private var isExpanded: Bool { expandedPaths.contains(item.url.path) }

    var body: some View {
        VStack(spacing: 0) {
            HStack(spacing: 4) {
                Spacer().frame(width: indentation)
                Group {
                    if item.isDirectory {
                        Image(systemName: isExpanded ? "chevron.down" : "chevron.right")
                            .font(.system(size: 10, weight: .semibold))
                            .foregroundStyle(.secondary)
                            .frame(width: 16, height: 16)
                            .contentShape(Rectangle())
                            .onTapGesture {
                                if isExpanded {
                                    expandedPaths.remove(item.url.path)
                                } else {
                                    expandedPaths.insert(item.url.path)
                                }
                            }
                    } else {
                        Color.clear.frame(width: 16, height: 16)
                    }
                }
                Image(nsImage: item.icon)
                    .resizable()
                    .scaledToFit()
                    .frame(width: 16, height: 16)
                if isRenaming {
                    TextField("", text: $editingName)
                        .font(.system(size: 13))
                        .focused($nameFocused)
                        .onSubmit { commitRename() }
                        .onAppear { nameFocused = true }
                        .onChange(of: nameFocused) { _, focused in
                            if !focused { isRenaming = false }
                        }
                } else {
                    Text(item.name)
                        .font(.system(size: 13))
                        .lineLimit(1)
                        .truncationMode(.middle)
                        .help(item.name)
                }
                Spacer()
            }
            .frame(height: 28)
            .background(isHovered ? Color.accentColor.opacity(0.08) : Color.clear)
            .onHover { isHovered = $0 }
            .onTapGesture(count: 2) {
                guard !isRenaming else { return }
                if item.isDirectory { onNavigateInto(item.url) } else { onOpenFile(item.url) }
            }
            .contextMenu {
                Button("重命名") { editingName = item.name; isRenaming = true }
                Divider()
                Button("删除", role: .destructive) { showDeleteConfirm = true }
            }
            .alert("确认删除", isPresented: $showDeleteConfirm) {
                Button("删除", role: .destructive) { onDelete(item) }
                Button("取消", role: .cancel) {}
            } message: {
                Text("确定要将 \(item.name) 移到废纸篓吗？")
            }
            .alert("修改扩展名", isPresented: Binding(
                get: { pendingNewName != nil },
                set: { if !$0 { pendingNewName = nil } }
            )) {
                Button("确认修改") {
                    if let n = pendingNewName { onRename(item, n) }
                    pendingNewName = nil
                }
                Button("取消", role: .cancel) { pendingNewName = nil }
            } message: {
                Text("修改文件扩展名可能导致文件无法正常打开，确定要继续吗？")
            }

            if isExpanded && item.isDirectory {
                if children.isEmpty {
                    Color.clear
                        .onAppear { loadChildren() }
                } else if children.isEmpty {
                    HStack {
                        Spacer().frame(width: indentation + 36)
                        Text("空文件夹")
                            .font(.caption)
                            .foregroundStyle(.tertiary)
                        Spacer()
                    }
                    .frame(height: 24)
                } else {
                    ForEach(children) { child in
                        VStack(spacing: 0) {
                            FileTreeNode(
                                item: child,
                                level: level + 1,
                                expandedPaths: $expandedPaths,
                                onNavigateInto: onNavigateInto,
                                onOpenFile: onOpenFile,
                                onDelete: onDelete,
                                onRename: onRename
                            )
                            Divider().padding(.leading, indentation + 44)
                        }
                    }
                }
            }
        }
    }

    private func loadChildren() {
        let fm = FileManager.default
        guard let contents = try? fm.contentsOfDirectory(
            at: item.url,
            includingPropertiesForKeys: [.isDirectoryKey],
            options: .skipsHiddenFiles
        ) else { return }
        children = contents.map { fileURL in
            let isDir = (try? fileURL.resourceValues(forKeys: [.isDirectoryKey]))?.isDirectory ?? false
            return FileItem(
                url: fileURL,
                name: fileURL.lastPathComponent,
                isDirectory: isDir,
                icon: NSWorkspace.shared.icon(forFile: fileURL.path)
            )
        }
        .sorted {
            if $0.isDirectory != $1.isDirectory { return $0.isDirectory }
            return $0.name.localizedCaseInsensitiveCompare($1.name) == .orderedAscending
        }
    }

    private func commitRename() {
        let newName = editingName.trimmingCharacters(in: .whitespaces)
        guard !newName.isEmpty, newName != item.name else { isRenaming = false; return }
        let oldExt = item.url.pathExtension.lowercased()
        let newExt = (newName as NSString).pathExtension.lowercased()
        if !item.isDirectory && !oldExt.isEmpty && oldExt != newExt {
            pendingNewName = newName
            isRenaming = false
        } else {
            onRename(item, newName)
            isRenaming = false
        }
    }
}

// MARK: - Text File Preview

struct TextFilePreviewView: View {
    let url: URL

    @State private var content: String = ""
    @State private var loadError = false

    private var isCodeFile: Bool {
        let codeExts: Set<String> = [
            "swift", "js", "ts", "tsx", "jsx", "py", "html", "htm", "css",
            "xml", "sh", "bash", "zsh", "c", "cpp", "cc", "h", "hpp",
            "java", "kt", "rb", "go", "rs", "toml", "json", "yaml", "yml",
            "sql", "ini", "cfg", "conf"
        ]
        return codeExts.contains(url.pathExtension.lowercased())
    }

    var body: some View {
        Group {
            if loadError {
                VStack(spacing: 10) {
                    Image(systemName: "exclamationmark.triangle")
                        .font(.system(size: 40))
                        .foregroundStyle(.secondary)
                    Text("无法读取文件内容")
                        .foregroundStyle(.secondary)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            } else {
                ScrollView([.vertical, .horizontal]) {
                    Text(content)
                        .font(isCodeFile ? .system(.body, design: .monospaced) : .body)
                        .textSelection(.enabled)
                        .frame(maxWidth: .infinity, alignment: .leading)
                        .padding(16)
                }
            }
        }
        .background(Color(NSColor.windowBackgroundColor))
        .onAppear { loadContent() }
        .onChange(of: url) { _, _ in loadContent() }
    }

    private func loadContent() {
        if let text = try? String(contentsOf: url, encoding: .utf8) {
            content = text
        } else if let text = try? String(contentsOf: url, encoding: .isoLatin1) {
            content = text
        } else {
            loadError = true
        }
    }
}

// MARK: - Image File Preview

struct ImageFilePreviewView: View {
    let url: URL

    @State private var nsImage: NSImage? = nil

    var body: some View {
        Group {
            if let img = nsImage {
                Image(nsImage: img)
                    .resizable()
                    .scaledToFit()
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                    .padding(16)
            } else {
                VStack(spacing: 10) {
                    Image(systemName: "photo")
                        .font(.system(size: 40))
                        .foregroundStyle(.secondary)
                    Text("无法加载图片")
                        .foregroundStyle(.secondary)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            }
        }
        .background(Color(NSColor.windowBackgroundColor))
        .onAppear { nsImage = NSImage(contentsOf: url) }
        .onChange(of: url) { _, _ in nsImage = NSImage(contentsOf: url) }
    }
}

// MARK: - Status Bar

struct StatusBarView: View {
    let currentPath: URL?

    var body: some View {
        HStack(spacing: 6) {
            if let path = currentPath {
                Image(systemName: statusIcon(for: path))
                    .foregroundStyle(.secondary)
                    .font(.caption)
                Text(path.path)
                    .font(.caption)
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
                    .truncationMode(.middle)
                    .textSelection(.enabled)
            } else {
                Text("未选择目录")
                    .font(.caption)
                    .foregroundStyle(.tertiary)
            }
            Spacer()
        }
        .padding(.horizontal, 12)
        .padding(.vertical, 5)
        .background(Color(NSColor.controlBackgroundColor))
        .overlay(alignment: .top) { Divider() }
    }

    private func statusIcon(for url: URL) -> String {
        let ext = url.pathExtension.lowercased()
        if imageExtensions.contains(ext) { return "photo" }
        if textExtensions.contains(ext)  { return "doc.text" }
        return "folder.fill"
    }
}

// MARK: - Data Model

@Model
final class Item {
    var timestamp: Date

    init(timestamp: Date) {
        self.timestamp = timestamp
    }
}
