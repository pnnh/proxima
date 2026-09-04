import AppKit
import SwiftData
import SwiftUI
import ScintillaKit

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
    let fileSize: Int64?
    let modificationDate: Date?
    let typeDescription: String

    /// Human-readable size (B/KB/MB/GB…). Directories and unreadable sizes show "--".
    var formattedSize: String {
        guard !isDirectory, let size = fileSize else { return "--" }
        return ByteCountFormatter.string(fromByteCount: size, countStyle: .file)
    }

    /// Localized, human-readable last modification date/time. Missing values show "--".
    var formattedModificationDate: String {
        guard let date = modificationDate else { return "--" }
        return FileItem.modificationDateFormatter.string(from: date)
    }

    /// System-provided localized kind description (e.g. "Folder", "PDF Document"). Empty shows "--".
    var displayTypeDescription: String {
        typeDescription.isEmpty ? "--" : typeDescription
    }

    private static let modificationDateFormatter: DateFormatter = {
        let formatter = DateFormatter()
        formatter.dateStyle = .medium
        formatter.timeStyle = .short
        return formatter
    }()
}

enum RightPanelState {
    case directory
    case textPreview(URL)
    case imagePreview(URL)
    case textEdit(URL)
}

enum ViewMode { case grid, list }

// MARK: - List Column Layout (Finder-style header)

/// Fixed horizontal gap (divider line + padding) between list-view columns.
/// Shared by the header and data rows so column boundaries line up exactly.
let listColumnGap: CGFloat = 9

/// Identifies one sortable/resizable column in the list-view header.
enum ColumnKey: CaseIterable {
    case name, size, modified, kind

    var title: String {
        switch self {
        case .name:     return "名称"
        case .size:     return "大小"
        case .modified: return "修改时间"
        case .kind:     return "类型"
        }
    }
}

/// Shared column widths + sort state for the list-view header and its data rows.
/// Injected via `.environmentObject` so the recursive `FileTreeNode` tree doesn't need
/// per-level parameter threading.
final class ListColumnLayout: ObservableObject {
    @Published var nameWidth: CGFloat = 260
    @Published var sizeWidth: CGFloat = 90
    @Published var modifiedWidth: CGFloat = 160
    @Published var kindWidth: CGFloat = 120

    @Published var sortColumn: ColumnKey = .name
    @Published var sortAscending: Bool = true

    static let nameWidthRange: ClosedRange<CGFloat> = 120...480
    static let sizeWidthRange: ClosedRange<CGFloat> = 70...160
    static let modifiedWidthRange: ClosedRange<CGFloat> = 120...260
    static let kindWidthRange: ClosedRange<CGFloat> = 90...220

    /// Toggles direction if `column` is already the sort column, otherwise switches
    /// to `column` with ascending order.
    func selectSortColumn(_ column: ColumnKey) {
        if sortColumn == column {
            sortAscending.toggle()
        } else {
            sortColumn = column
            sortAscending = true
        }
    }
}

/// Sorts list-view items: directories first (existing convention), then by `column`/`ascending`.
func sortedFileItems(_ items: [FileItem], by column: ColumnKey, ascending: Bool) -> [FileItem] {
    items.sorted { a, b in
        if a.isDirectory != b.isDirectory { return a.isDirectory }
        switch column {
        case .name:
            let order = a.name.localizedCaseInsensitiveCompare(b.name)
            return ascending ? order == .orderedAscending : order == .orderedDescending
        case .size:
            let av = a.fileSize ?? -1, bv = b.fileSize ?? -1
            return ascending ? av < bv : av > bv
        case .modified:
            let av = a.modificationDate ?? .distantPast, bv = b.modificationDate ?? .distantPast
            return ascending ? av < bv : av > bv
        case .kind:
            let order = a.typeDescription.localizedCaseInsensitiveCompare(b.typeDescription)
            return ascending ? order == .orderedAscending : order == .orderedDescending
        }
    }
}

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
    @EnvironmentObject private var appLanguage: AppLanguageStore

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
    @State private var editIsDirty: Bool = false
    @State private var showUnsavedAlert: Bool = false
    @State private var previewLexer: ScintillaLexer = .plaintext
    @State private var editLexer: ScintillaLexer = .plaintext

    /// The security-scoped root URL we are currently accessing.
    /// Must be stopped when switching roots or the app quits.
    @State private var accessedRootURL: URL? = nil

    /// Path of a newly inserted folder waiting for @Query to refresh
    /// so we can assign its PersistentIdentifier to selectedFolderID.
    @State private var pendingSelectPath: String? = nil

    @State private var sidebarWidth: CGFloat = 220

    /// Locations with an in-flight vulcan UpdateIndex request (auto or manual trigger).
    @State private var indexingLocationIDs: Set<PersistentIdentifier> = []

    // Toolbar search (vulcan-backed)
    @State private var isSearchFieldExpanded: Bool = false
    @State private var searchKeyword: String = ""
    @State private var searchResults: [FileItem] = []
    @State private var searchInFlight: Bool = false
    @State private var searchHasMore: Bool = false
    @State private var searchIndexInProgress: Bool = false
    @State private var searchErrorMessage: String? = nil
    @State private var searchErrorCode: Int32? = nil
    @State private var locationsReadonly: Set<PersistentIdentifier> = []

    // Address bar (FR-004–FR-020)
    @State private var isAddressBarEditing: Bool = false
    @State private var addressBarDraft: String = ""
    @State private var addressBarErrorMessage: String? = nil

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
        case .textEdit(let url):     return url
        }
    }

    private var existingFileNames: Set<String> { Set(fileItems.map { $0.name }) }

    /// True while a non-empty search keyword is active — drives the content area
    /// data source switch between normal browsing and vulcan search results.
    private var isSearchActive: Bool {
        isSearchFieldExpanded && !searchKeyword.trimmingCharacters(in: .whitespaces).isEmpty
    }

    /// True when vulcan has reported the currently selected location as
    /// read-only / unindexable (FR-017) — the search entry stays disabled.
    private var isCurrentLocationReadonly: Bool {
        guard let id = selectedFolderID else { return false }
        return locationsReadonly.contains(id)
    }

    private var displayedFileItems: [FileItem] {
        isSearchActive ? searchResults : fileItems
    }

    /// Virtual path shown in the address bar: "<位置>/子目录1/子目录2" (FR-005/FR-007).
    /// Directories only — never includes a file name (FR-006; `statusPath`/preview states
    /// still derive from `currentDirectory`, not the previewed file, so this stays correct
    /// across `.textPreview`/`.imagePreview`/`.textEdit`).
    ///
    /// Prefers the sidebar-selected location when it contains the current directory;
    /// otherwise scans all saved locations for one that does, so a jump landing inside a
    /// *different* known location still renders with that location's name (FR-018) rather
    /// than the stale `selectedFolderID`. Falls back to the raw path when the current
    /// directory isn't inside any saved location, and to "" when there is no current
    /// directory at all.
    private var virtualPathText: String {
        guard let dir = currentDirectory else { return "" }
        let currentPath = dir.path

        let matchingFolder: SavedFolder?
        if let id = selectedFolderID,
           let selected = savedFolders.first(where: { $0.id == id }),
           currentPath.hasPrefix(selected.path) {
            matchingFolder = selected
        } else {
            matchingFolder = savedFolders.first { currentPath.hasPrefix($0.path) }
        }

        guard let folder = matchingFolder else { return currentPath }
        var remainder = String(currentPath.dropFirst(folder.path.count))
        if remainder.hasPrefix("/") { remainder.removeFirst() }
        return remainder.isEmpty ? folder.displayName : "\(folder.displayName)/\(remainder)"
    }

    /// True when the current browsed directory's path is already a saved "位置"
    /// (exact path match, FR-024).
    private var isCurrentDirectoryFavorited: Bool {
        guard let dir = currentDirectory else { return false }
        return savedFolders.contains { $0.path == dir.path }
    }

    /// Toolbar address bar (FR-004–FR-027): read-only virtual path + favorite star, or an
    /// editable `TextField` when `isAddressBarEditing`. ESC handling mirrors `searchFieldView`'s
    /// dual-path pattern (research.md §5 / §10 of the 007 research doc it reuses). Placed at
    /// `.principal` (research.md §9), which only centers content at its intrinsic size — it does
    /// NOT grow to fill leading/trailing space on its own (that assumption was wrong, see the
    /// address-bar-toolbar-layout bug fix). `FlexibleToolbarItemBridge` below is what actually
    /// makes the underlying `NSToolbarItem` resizable; `.frame(maxWidth: .infinity, ...)` alone
    /// is inert without it.
    @ViewBuilder
    private var addressBarView: some View {
        HStack(spacing: 4) {
            if isAddressBarEditing {
                TextField("", text: $addressBarDraft)
                    .textFieldStyle(.plain)
                    .font(.system(size: 12))
                    .onSubmit(submitAddressBar)
                // Invisible Esc handler — SwiftUI's keyboard-shortcut registration is more
                // reliable than .onExitCommand for a TextField hosted inside a toolbar item.
                Button(action: cancelAddressBarEditing) {
                    EmptyView()
                }
                .keyboardShortcut(.escape, modifiers: [])
                .frame(width: 0, height: 0)
                .opacity(0)
            } else {
                Text(virtualPathText)
                    .font(.system(size: 12))
                    .lineLimit(1)
                    .truncationMode(.head)
                    .foregroundStyle(virtualPathText.isEmpty ? Color.secondary : Color.primary)
                    .help(currentDirectory?.path ?? "")
                    .contentShape(Rectangle())
                    .onTapGesture {
                        addressBarDraft = virtualPathText
                        addressBarErrorMessage = nil
                        isAddressBarEditing = true
                    }
                Spacer(minLength: 4)
                Button(action: toggleFavoriteCurrentDirectory) {
                    Image(systemName: isCurrentDirectoryFavorited ? "star.fill" : "star")
                        .foregroundStyle(isCurrentDirectoryFavorited ? Color.yellow : Color.secondary)
                }
                .buttonStyle(.plain)
                .disabled(currentDirectory == nil)
                .help(isCurrentDirectoryFavorited ? "取消收藏" : "收藏此目录")
            }
        }
        .padding(.horizontal, 6)
        .padding(.vertical, 3)
        .background(RoundedRectangle(cornerRadius: 6).fill(Color(NSColor.textBackgroundColor)))
        .background(FlexibleToolbarItemBridge().frame(width: 0, height: 0))
        .frame(minWidth: 160, maxWidth: .infinity, alignment: .leading)
        .onExitCommand(perform: cancelAddressBarEditing)
    }

    @ViewBuilder
    private var searchFieldView: some View {
        HStack(spacing: 6) {
            Image(systemName: "magnifyingglass")
                .foregroundStyle(.secondary)
                .onTapGesture { exitSearch() }
            TextField("Search", text: $searchKeyword)
                .textFieldStyle(.plain)
                .frame(width: 180)
            if searchInFlight {
                ProgressView()
                    .controlSize(.small)
            } else if !searchKeyword.isEmpty {
                Button(action: exitSearch) {
                    Image(systemName: "xmark.circle.fill")
                }
                .buttonStyle(.plain)
                .foregroundStyle(.secondary)
            }
            // Invisible Esc handler — SwiftUI's keyboard-shortcut registration is more
            // reliable than .onExitCommand for a TextField hosted inside a toolbar item
            // (see research.md §10), so both paths are kept as a safety net.
            Button(action: exitSearch) {
                EmptyView()
            }
            .keyboardShortcut(.escape, modifiers: [])
            .frame(width: 0, height: 0)
            .opacity(0)
        }
        .padding(.horizontal, 6)
        .padding(.vertical, 3)
        //.background(RoundedRectangle(cornerRadius: 6).fill(Color(NSColor.controlBackgroundColor)))
        .background(Color.clear)
        .overlay(RoundedRectangle(cornerRadius: 6).stroke(Color.clear.opacity(0.3), lineWidth: 0.5))
        .onExitCommand(perform: exitSearch)
    }

    /// Below-results hint: index-not-ready takes priority over the
    /// "too many results" hint (FR-011/FR-012) — they must never be shown
    /// together, and neither is a substitute for the other.
    @ViewBuilder
    private var searchResultBanner: some View {
        if searchIndexInProgress {
            searchHintBar("Index not finished yet — please retry shortly.")
        } else if searchHasMore {
            searchHintBar("Too many results — refine your keyword to narrow them down.")
        }
    }

    /// Shown in place of the results list when vulcan is unreachable or
    /// returns a business error (FR-013): short message + vulcan error code.
    private func searchErrorView(message: String, code: Int32?) -> some View {
        VStack(spacing: 8) {
            Image(systemName: "exclamationmark.triangle")
                .font(.system(size: 32))
                .foregroundStyle(.secondary)
            Text(message)
                .font(.callout)
                .multilineTextAlignment(.center)
            if let code {
                Text("vulcan error code: \(code)")
                    .font(.caption)
                    .foregroundStyle(.secondary)
            }
        }
        .padding(24)
        .background(Color(NSColor.windowBackgroundColor))
    }

    private func searchHintBar(_ text: String) -> some View {
        Text(text)
            .font(.footnote)
            .foregroundStyle(.secondary)
            .frame(maxWidth: .infinity, alignment: .leading)
            .padding(.horizontal, 12)
            .padding(.vertical, 6)
            .background(Color(NSColor.controlBackgroundColor))
            .overlay(alignment: .top) { Divider() }
    }

    var body: some View {
        Group {
            if case .directory = panelState {
                HStack(spacing: 0) {
                    SidebarView(
                        onOpenFolder: openFolder,
                        savedFolders: savedFolders,
                        selectedFolderID: selectedFolderID,
                        indexingLocationIDs: indexingLocationIDs,
                        onSelectFolder: navigateToSavedFolder,
                        onMove: moveItems,
                        onRemoveFolder: removeSavedFolder,
                        onRefreshIndex: refreshLocationIndex
                    )
                    .frame(width: sidebarWidth)

                    // Draggable resize handle — visually identical to status bar top border
                    SidebarResizeHandle(sidebarWidth: $sidebarWidth)

                    VStack(spacing: 0) {
                        if isSearchActive, let message = searchErrorMessage {
                            searchErrorView(message: message, code: searchErrorCode)
                                .frame(maxWidth: .infinity, maxHeight: .infinity)
                        } else {
                            ContentAreaView(
                                fileItems: displayedFileItems,
                                currentDirectory: currentDirectory,
                                viewMode: viewMode,
                                onNavigateInto: navigateInto,
                                onOpenFile: openFile,
                                onDelete: deleteItem,
                                onRename: renameItem,
                                onMove: moveItems
                            )
                            .frame(maxWidth: .infinity, maxHeight: .infinity)

                            if isSearchActive {
                                searchResultBanner
                            }
                            if let message = addressBarErrorMessage {
                                searchHintBar(message)
                            }
                        }
                    }
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            } else {
                rightPanel
                    .frame(maxWidth: .infinity, maxHeight: .infinity)
            }
        }
        .frame(maxWidth: .infinity, maxHeight: .infinity)
        .overlay(alignment: .top) { Divider() }
        .safeAreaInset(edge: .bottom, spacing: 0) {
            StatusBarView(currentPath: statusPath)
        }
        .toolbarBackground(Color(NSColor.controlBackgroundColor), for: .windowToolbar)
        .toolbarBackground(.visible, for: .windowToolbar)
        // Release security-scoped access when the view goes away
        .onDisappear { accessedRootURL?.stopAccessingSecurityScopedResource() }
        .alert("Unsaved Changes", isPresented: $showUnsavedAlert) {
            Button("Discard", role: .destructive) {
                editIsDirty = false
                panelState = .directory
            }
            Button("Cancel", role: .cancel) { }
        } message: {
            Text("You have unsaved changes. Do you want to discard them?")
        }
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
        .onChange(of: searchKeyword)   { _, _ in performSearch() }
        .sheet(isPresented: $showNewFolderSheet) {
            NewFolderSheet(existingNames: existingFileNames, onCreate: createFolder)
        }
        .sheet(isPresented: $showNewFileSheet) {
            NewFileSheet(existingNames: existingFileNames, onCreate: createTextFile)
        }
        .toolbar(removing: .title)
        .toolbar {
            // ── Navigation (leading) ─────────────────────────────
            ToolbarItemGroup(placement: .navigation) {
                switch panelState {
                case .directory:
                    Button(action: goBack) {
                        Image(systemName: "chevron.left")
                    }
                    .disabled(!canGoBack)
                    .help(appLanguage.text(.back))

                    Button(action: goForward) {
                        Image(systemName: "chevron.right")
                    }
                    .disabled(!canGoForward)
                    .help(appLanguage.text(.forward))

                    Button(action: goUp) {
                        Image(systemName: "arrow.up")
                    }
                    .disabled(!canGoUp)
                    .help(appLanguage.text(.upLevel))

                case .textPreview, .imagePreview, .textEdit:
                    Button(action: backToDirectory) {
                        Image(systemName: "chevron.left")
                    }
                    .help(appLanguage.text(.returnToDirectory))
                }
            }

            // ── Address bar (fills the space between .navigation and .primaryAction) ──
            // Replaces the old centred static title (FR-003/FR-004). Directories
            // only, never a file name (FR-006) — `virtualPathText` derives purely
            // from `currentDirectory`, which preview/edit states never clear. Uses
            // `.principal` (not `.navigation`) so NSToolbar gives it the flexible middle
            // space while `.navigation`/`.primaryAction` stay fixed at their edges
            // (research.md §9 — putting it in `.navigation` broke the search/settings
            // group's fixed right-side layout).
            ToolbarItem(placement: .principal) {
                addressBarView
            }.sharedBackgroundVisibility(.visible)

            // ── Actions (trailing) ───────────────────────────────
            ToolbarItemGroup(placement: .primaryAction) {
                if case .directory = panelState {
                    if isSearchFieldExpanded {
                        searchFieldView
                    } else {
                        Button(action: { isSearchFieldExpanded = true }) {
                            Image(systemName: "magnifyingglass")
                        }
                        .background(Color.clear)
                        .disabled(currentDirectory == nil || isCurrentLocationReadonly)
                        .help(isCurrentLocationReadonly
                              ? "This location doesn't support search (read-only)."
                              : "Search")
                    }

                    // Remaining actions stay visible while the search field is expanded
                    // (FR-005 update, 2026-09-04) — the system's native toolbar overflow
                    // menu handles narrow windows instead of hiding them ourselves.
                    Button(action: { showNewFolderSheet = true }) {
                        Image(systemName: "folder.badge.plus")
                    }
                    .disabled(currentDirectory == nil)
                    .help(appLanguage.text(.newFolder))

                    Button(action: { showNewFileSheet = true }) {
                        Image(systemName: "doc.badge.plus")
                    }
                    .disabled(currentDirectory == nil)
                    .help(appLanguage.text(.newTextFile))

                    Divider()

                    Button(action: { sortAscending.toggle() }) {
                        Image(systemName: sortAscending ? "arrow.up" : "arrow.down")
                    }
                    .help(sortAscending ? appLanguage.text(.sortAscendingHelp) : appLanguage.text(.sortDescendingHelp))

                    Divider()

                    Button(action: { showHiddenFiles.toggle() }) {
                        Image(systemName: showHiddenFiles ? "eye" : "eye.slash")
                    }
                    .help(showHiddenFiles ? appLanguage.text(.showHiddenFiles) : appLanguage.text(.hideHiddenFiles))

                    Button(action: { showExcluded.toggle() }) {
                        Image(systemName: "xmark.circle")
                    }
                    .foregroundStyle(showExcluded ? Color.accentColor : Color.secondary)
                    .help(showExcluded ? appLanguage.text(.showExcludedFiles) : appLanguage.text(.hideExcludedFiles))

                    Picker(appLanguage.text(.viewMode), selection: $viewMode) {
                        Image(systemName: "square.grid.2x2").tag(ViewMode.grid)
                        Image(systemName: "list.bullet").tag(ViewMode.list)
                    }
                    .pickerStyle(.segmented)
                    .help(appLanguage.text(.switchViewMode))
                    .frame(width: 64)
                }

                switch panelState {
                case .textPreview:
                    Text(previewLexer.displayName)
                        .font(.system(size: 12, weight: .regular))
                        .padding(.horizontal, 6)
                        .padding(.vertical, 3)
                        .background(
                            RoundedRectangle(cornerRadius: 5)
                                .fill(Color(NSColor.controlBackgroundColor))
                        )
                        .overlay(
                            RoundedRectangle(cornerRadius: 5)
                                .stroke(Color.secondary.opacity(0.35), lineWidth: 0.5)
                        )
                        .help("Current syntax format")

                    Menu {
                        ForEach(ScintillaLexer.allCases) { lex in
                            Button(lex.displayName) { previewLexer = lex }
                        }
                    } label: {
                        Image(systemName: "chevron.up.chevron.down")
                    }
                    .help("Select Language")

                    Button(action: {
                        if case .textPreview(let previewURL) = panelState {
                            panelState = .textEdit(previewURL)
                        }
                    }) {
                        Image(systemName: "square.and.pencil")
                    }
                    .help("Edit File")

                case .textEdit:
                    Text(editLexer.displayName)
                        .font(.system(size: 12, weight: .regular))
                        .padding(.horizontal, 6)
                        .padding(.vertical, 3)
                        .background(
                            RoundedRectangle(cornerRadius: 5)
                                .fill(Color(NSColor.controlBackgroundColor))
                        )
                        .overlay(
                            RoundedRectangle(cornerRadius: 5)
                                .stroke(Color.secondary.opacity(0.35), lineWidth: 0.5)
                        )
                        .help("Current syntax format")

                    Menu {
                        ForEach(ScintillaLexer.allCases) { lex in
                            Button(lex.displayName) { editLexer = lex }
                        }
                    } label: {
                        Image(systemName: "chevron.up.chevron.down")
                    }
                    .help("Select Language")

                default:
                    Button(action: { router.navigate(to: .settings) }) {
                        Image(systemName: "gearshape")
                    }
                    .help(appLanguage.text(.settingsHelp))
                }
            }
        }
    }

    private var principalTitle: String {
        switch panelState {
        case .directory:
            return currentDirectory?.lastPathComponent ?? "Kepler"
        case .textPreview(let url), .imagePreview(let url), .textEdit(let url):
            return url.lastPathComponent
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
                onRename: renameItem,
                onMove: moveItems
            )
        case .textPreview(let url):
            TextFilePreviewView(url: url, lexer: $previewLexer)
                .onAppear { previewLexer = FileTypeDetectionService.lexer(for: url) }
        case .imagePreview(let url):
            ImageFilePreviewView(url: url)
        case .textEdit(let url):
            TextFileEditView(url: url, isDirty: $editIsDirty, lexer: $editLexer)
                .onAppear { editLexer = FileTypeDetectionService.lexer(for: url) }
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
        panel.message = appLanguage.text(.chooseFolder)
        panel.prompt  = appLanguage.text(.open)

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
        refreshLocationIndex(folder)
    }

    /// Removes `folder` from the sidebar "位置" list only — deliberately does
    /// not touch the `.vulcan` index data already written under that
    /// directory (FR-019, clarified: no "delete index" capability is offered).
    private func removeSavedFolder(_ folder: SavedFolder) {
        if folder.id == selectedFolderID { selectedFolderID = nil }
        modelContext.delete(folder)
    }

    /// Lazily connects to vulcan on first use — there is no explicit "connect"
    /// UI for vulcan (unlike the MagneticGRPCClient ModelTestPage flow), since
    /// indexing/search are triggered implicitly by browsing, not by the user
    /// opening a dedicated settings screen first.
    private func ensureVulcanConnected() async {
        if VulcanGRPCClient.shared.connectionState == .disconnected {
            await VulcanGRPCClient.shared.connect()
        }
    }

    /// Requests vulcan to build/refresh the index for `folder`. No-ops if a
    /// request for this location is already in flight (dedup, FR-020); used
    /// both for the automatic trigger above and the "刷新位置索引" context
    /// menu action.
    private func refreshLocationIndex(_ folder: SavedFolder) {
        guard !indexingLocationIDs.contains(folder.id) else { return }
        indexingLocationIDs.insert(folder.id)

        Task {
            defer { indexingLocationIDs.remove(folder.id) }
            do {
                await ensureVulcanConnected()
                let response = try await VulcanGRPCClient.shared.updateIndex(locationPath: folder.path)
                if response.errorCode == .locationReadonly {
                    locationsReadonly.insert(folder.id)
                } else if !response.success {
                    searchErrorMessage = response.message
                    searchErrorCode    = Int32(response.errorCode.rawValue)
                }
            } catch {
                searchErrorMessage = error.localizedDescription
                searchErrorCode    = nil
            }
        }
    }

    /// Collapses the search field and clears the keyword — shared by the
    /// Esc handlers, the clear icon, and tapping the blank title bar area.
    private func exitSearch() {
        isSearchFieldExpanded = false
        searchKeyword = ""
    }

    /// Runs a vulcan keyword search scoped to the currently selected location
    /// (and, if browsing a subfolder, to that subfolder). No-ops on an empty
    /// keyword, leaving `searchResults` untouched — `isSearchActive` already
    /// falls back to normal browsing in that case.
    private func performSearch() {
        let trimmed = searchKeyword.trimmingCharacters(in: .whitespaces)
        guard !trimmed.isEmpty,
              let folderID = selectedFolderID,
              let folder = savedFolders.first(where: { $0.id == folderID }),
              let currentDirectory
        else { return }

        let locationPath = folder.path
        var subDir = ""
        let currentPath = currentDirectory.path
        if currentPath.hasPrefix(locationPath), currentPath.count > locationPath.count {
            subDir = String(currentPath.dropFirst(locationPath.count))
            if subDir.hasPrefix("/") { subDir.removeFirst() }
        }

        searchInFlight = true
        searchErrorMessage = nil
        searchErrorCode    = nil
        Task {
            defer { searchInFlight = false }
            do {
                await ensureVulcanConnected()
                let response = try await VulcanGRPCClient.shared.search(
                    locationPath: locationPath, subDir: subDir, keyword: trimmed
                )
                if response.errorCode == .indexNotReady {
                    // Not yet indexed / a previous attempt failed — same user-facing
                    // treatment as "still indexing" (FR-009/FR-012), not a hard error.
                    searchResults = []
                    searchHasMore = false
                    searchIndexInProgress = true
                    return
                }
                guard response.errorCode == .ok else {
                    searchResults = []
                    searchHasMore = false
                    searchIndexInProgress = false
                    if response.errorCode == .locationReadonly, let folderID = selectedFolderID {
                        locationsReadonly.insert(folderID)
                    }
                    searchErrorMessage = response.message
                    searchErrorCode    = Int32(response.errorCode.rawValue)
                    return
                }
                searchHasMore          = response.hasMore
                searchIndexInProgress  = response.indexInProgress
                searchResults = response.indexInProgress ? [] : response.items.map { item in
                    let url = URL(fileURLWithPath: locationPath).appendingPathComponent(item.relativePath)
                    return FileItem(
                        url: url,
                        name: item.name,
                        isDirectory: item.isDirectory,
                        icon: NSWorkspace.shared.icon(forFile: url.path),
                        fileSize: item.isDirectory ? nil : item.size,
                        modificationDate: item.modifiedTime > 0
                            ? Date(timeIntervalSince1970: TimeInterval(item.modifiedTime)) : nil,
                        typeDescription: item.kind
                    )
                }
            } catch {
                searchResults = []
                searchHasMore = false
                searchIndexInProgress = false
                searchErrorMessage = error.localizedDescription
                searchErrorCode    = nil
            }
        }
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
        alert.messageText     = appLanguage.inaccessibleFolderTitle(folder.displayName)
        alert.informativeText = appLanguage.text(.bookmarkInvalidDescription)
        alert.alertStyle      = .warning
        alert.addButton(withTitle: appLanguage.text(.remove))
        alert.addButton(withTitle: appLanguage.text(.cancel))
        if alert.runModal() == .alertFirstButtonReturn {
            modelContext.delete(folder)
        }
    }

    /// Discards any in-progress address bar edit and clears its error banner.
    /// Called by every path that changes `currentDirectory` — this covers both a
    /// successful address bar submit (FR-016) and any external navigation while the
    /// address bar is mid-edit (FR-020, `goUp`/`navigateToSavedFolder` included since
    /// they funnel through `navigateInto`).
    private func discardAddressBarEditing() {
        isAddressBarEditing = false
        addressBarDraft = ""
        addressBarErrorMessage = nil
    }

    private func navigateInto(_ url: URL) {
        discardAddressBarEditing()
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
        discardAddressBarEditing()
        historyIndex -= 1
        let url = history[historyIndex]
        currentDirectory = url
        panelState = .directory
        loadFiles(from: url)
    }

    private func goForward() {
        guard canGoForward else { return }
        discardAddressBarEditing()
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

    private func cancelAddressBarEditing() {
        discardAddressBarEditing()
    }

    /// Toggles `currentDirectory` in/out of the saved "位置" list (FR-025) — the address
    /// bar's favorite star. Reuses `openFolder()`'s bookmark-creation pattern for adding and
    /// `removeSavedFolder(_:)` for removing (research.md §13); does not touch
    /// `currentDirectory`/`isAddressBarEditing`/`addressBarDraft`.
    private func toggleFavoriteCurrentDirectory() {
        guard let dir = currentDirectory else { return }
        if let existing = savedFolders.first(where: { $0.path == dir.path }) {
            removeSavedFolder(existing)
        } else {
            guard let bookmarkData = try? dir.bookmarkData(
                options: .withSecurityScope,
                includingResourceValuesForKeys: nil,
                relativeTo: nil
            ) else { return }
            let folder = SavedFolder(
                displayName: dir.lastPathComponent,
                path: dir.path,
                bookmarkData: bookmarkData
            )
            modelContext.insert(folder)
        }
    }

    /// Parses the address bar's submitted text per contracts/address-bar-input-contract.md.
    private enum AddressBarParseResult {
        /// `matchedLocation` is the saved location the virtual-path branch resolved
        /// against, or `nil` for the absolute-path branch — drives sidebar highlight
        /// sync/clear (FR-026/FR-027), independent of whether the resolved URL happens
        /// to fall inside some other saved location's root (that only affects display,
        /// FR-018, not this).
        case navigate(URL, matchedLocation: SavedFolder?)
        case rejectWithError(String)
        case rejectWithSystemPrompt
        case noOp
    }

    private func parseAddressBarInput(_ raw: String) -> AddressBarParseResult {
        let trimmed = raw.trimmingCharacters(in: .whitespaces)
        guard !trimmed.isEmpty else { return .noOp }

        func containsIllegalControlCharacter(_ s: String) -> Bool {
            s.unicodeScalars.contains { $0.value < 0x20 || $0.value == 0x7F }
        }

        let segments = trimmed.components(separatedBy: "/")

        // Virtual-path branch: first segment matches a saved location's displayName
        // exactly (case-sensitive; first match in savedFolders order — FR-010).
        if let first = segments.first, !first.isEmpty,
           let folder = savedFolders.first(where: { $0.displayName == first }) {
            let subSegments = segments.dropFirst()
            for seg in subSegments {
                if seg == "." || seg == ".." {
                    return .rejectWithError("路径中不能包含 . 或 ..，请填写完整目录名称")
                }
                if containsIllegalControlCharacter(seg) {
                    return .rejectWithError("路径中包含非法字符")
                }
            }
            var target = URL(fileURLWithPath: folder.path)
            for seg in subSegments where !seg.isEmpty {
                target.appendPathComponent(seg)
            }
            var isDirectory: ObjCBool = false
            guard FileManager.default.fileExists(atPath: target.path, isDirectory: &isDirectory),
                  isDirectory.boolValue else {
                return .rejectWithError("目录不存在或不是有效目录")
            }
            return .navigate(target, matchedLocation: folder)
        }

        // Absolute path branch: "/" or "file:///" prefix required (FR-011).
        let absolutePath: String
        if trimmed.hasPrefix("file:///"), let url = URL(string: trimmed) {
            absolutePath = url.path
        } else if trimmed.hasPrefix("/") {
            absolutePath = trimmed
        } else {
            return .rejectWithError("格式错误：需输入已收藏位置下的虚拟路径，或以 / 或 file:/// 开头的绝对路径")
        }

        if containsIllegalControlCharacter(absolutePath) {
            return .rejectWithError("路径中包含非法字符")
        }

        var isDirectory: ObjCBool = false
        guard FileManager.default.fileExists(atPath: absolutePath, isDirectory: &isDirectory),
              isDirectory.boolValue else {
            return .rejectWithError("目录不存在或不是有效目录")
        }

        // Actually attempt to read the directory (not just check permission bits) so
        // macOS TCC has a chance to surface its consent prompt on first access (FR-013,
        // research.md §7).
        guard (try? FileManager.default.contentsOfDirectory(atPath: absolutePath)) != nil else {
            return .rejectWithSystemPrompt
        }

        return .navigate(URL(fileURLWithPath: absolutePath), matchedLocation: nil)
    }

    private func submitAddressBar() {
        switch parseAddressBarInput(addressBarDraft) {
        case .noOp:
            break
        case .navigate(let url, let matchedLocation):
            navigateInto(url)
            // FR-026: virtual-path jump syncs sidebar highlight to the matched location.
            // FR-027: absolute-path jump (matchedLocation == nil) clears it, regardless of
            // whether the destination happens to fall inside some other saved location.
            selectedFolderID = matchedLocation?.id
        case .rejectWithError(let message):
            addressBarErrorMessage = message
        case .rejectWithSystemPrompt:
            addressBarErrorMessage = "无法访问该目录。如果系统刚弹出了权限请求，请点击「允许」；否则请在「系统设置 > 隐私与安全性」中为 Kepler 授予访问权限。"
        }
    }

    private func openFile(_ url: URL) {
        if let kind = fileKind(for: url) {
            panelState = kind
        } else {
            NSWorkspace.shared.open(url)
        }
    }

    private func backToDirectory() {
        if case .textEdit = panelState, editIsDirty {
            showUnsavedAlert = true
        } else {
            panelState = .directory
            editIsDirty = false
        }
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

        let resourceKeys: [URLResourceKey] = [
            .isDirectoryKey, .fileSizeKey, .contentModificationDateKey, .localizedTypeDescriptionKey
        ]
        fileItems = contents.map { fileURL in
            let values = try? fileURL.resourceValues(forKeys: Set(resourceKeys))
            return FileItem(
                url: fileURL,
                name: fileURL.lastPathComponent,
                isDirectory: values?.isDirectory ?? false,
                icon: NSWorkspace.shared.icon(forFile: fileURL.path),
                fileSize: values?.fileSize.map(Int64.init),
                modificationDate: values?.contentModificationDate,
                typeDescription: values?.localizedTypeDescription ?? ""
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

    private func moveItems(_ urls: [URL], to destination: URL) {
        for src in urls where src != destination {
            let dest = destination.appendingPathComponent(src.lastPathComponent)
            try? FileManager.default.moveItem(at: src, to: dest)
        }
        if let d = currentDirectory { loadFiles(from: d) }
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
    @EnvironmentObject private var appLanguage: AppLanguageStore
    @Environment(\.dismiss) private var dismiss
    @State private var name: String

    init(existingNames: Set<String>, onCreate: @escaping (String) -> Void) {
        self.existingNames = existingNames
        self.onCreate = onCreate
        _name = State(initialValue: "")
    }

    private var validationError: String? {
        let t = name.trimmingCharacters(in: .whitespaces)
        if t.isEmpty { return appLanguage.text(.nameCannotBeEmpty) }
        if t.contains("/") || t.contains("\0") { return appLanguage.text(.nameContainsIllegalCharacters) }
        if t == "." || t == ".." { return appLanguage.text(.invalidName) }
        if existingNames.contains(t) { return appLanguage.text(.nameAlreadyExists) }
        return nil
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 16) {
            Text(appLanguage.text(.newFolder)).font(.headline)
            VStack(alignment: .leading, spacing: 6) {
                TextField(appLanguage.text(.folderName), text: $name)
                    .textFieldStyle(.roundedBorder)
                    .onSubmit { confirm() }
                if let err = validationError {
                    Text(err).font(.caption).foregroundStyle(.red)
                }
            }
            HStack {
                Spacer()
                Button(appLanguage.text(.cancel)) { dismiss() }
                    .keyboardShortcut(.cancelAction)
                Button(appLanguage.text(.create)) { confirm() }
                    .keyboardShortcut(.defaultAction)
                    .disabled(validationError != nil)
            }
        }
        .padding(20)
        .frame(width: 320)
        .onAppear {
            if name.isEmpty {
                name = uniqueName(base: appLanguage.text(.newFolderDefaultName), existingNames: existingNames)
            }
        }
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
    @EnvironmentObject private var appLanguage: AppLanguageStore
    @Environment(\.dismiss) private var dismiss
    @State private var name: String

    init(existingNames: Set<String>, onCreate: @escaping (String) -> Void) {
        self.existingNames = existingNames
        self.onCreate = onCreate
        _name = State(initialValue: "")
    }

    /// Final file name: appends .txt if no extension was typed
    private var finalName: String {
        let t = name.trimmingCharacters(in: .whitespaces)
        guard !t.isEmpty else { return t }
        return (t as NSString).pathExtension.isEmpty ? t + ".txt" : t
    }

    private var validationError: String? {
        let t = name.trimmingCharacters(in: .whitespaces)
        if t.isEmpty { return appLanguage.text(.nameCannotBeEmpty) }
        if t.contains("/") || t.contains("\0") { return appLanguage.text(.nameContainsIllegalCharacters) }
        if t == "." || t == ".." { return appLanguage.text(.invalidName) }
        if existingNames.contains(finalName) { return appLanguage.text(.nameAlreadyExists) }
        return nil
    }

    var body: some View {
        VStack(alignment: .leading, spacing: 16) {
            Text(appLanguage.text(.newTextFile)).font(.headline)
            VStack(alignment: .leading, spacing: 6) {
                TextField(appLanguage.text(.fileNameOptionalExtension), text: $name)
                    .textFieldStyle(.roundedBorder)
                    .onSubmit { confirm() }
                if let err = validationError {
                    Text(err).font(.caption).foregroundStyle(.red)
                } else if !name.trimmingCharacters(in: .whitespaces).isEmpty {
                    Text(appLanguage.fileCreationSummary(finalName))
                        .font(.caption)
                        .foregroundStyle(.secondary)
                }
            }
            HStack {
                Spacer()
                Button(appLanguage.text(.cancel)) { dismiss() }
                    .keyboardShortcut(.cancelAction)
                Button(appLanguage.text(.create)) { confirm() }
                    .keyboardShortcut(.defaultAction)
                    .disabled(validationError != nil)
            }
        }
        .padding(20)
        .frame(width: 320)
        .onAppear {
            if name.isEmpty {
                name = uniqueFileName(stem: appLanguage.text(.newFileDefaultName), ext: "txt", existingNames: existingNames)
            }
        }
    }

    private func confirm() {
        guard validationError == nil else { return }
        onCreate(finalName)
        dismiss()
    }
}

// MARK: - Sidebar Resize Handle

// Removes the rounded-rect border that macOS Sonoma/Sequoia automatically
// sets on the .principal ToolbarItem (NSToolbarItem.isBordered = true).
private struct ToolbarBorderFix: NSViewRepresentable {
    func makeNSView(context: Context) -> NSView {
        let view = NSView()
        DispatchQueue.main.async {
            view.window?.toolbar?.items.forEach { $0.isBordered = false }
        }
        return view
    }
    func updateNSView(_ nsView: NSView, context: Context) {
        nsView.window?.toolbar?.items.forEach { $0.isBordered = false }
    }
}

// MARK: - Address Bar Flexible Width (AppKit bridge)

/// SwiftUI's `.toolbar` API gives every `ToolbarItem` an `NSToolbarItem` under the hood, but
/// exposes no way to mark one as resizable — `.principal` only centers content at its intrinsic
/// size (see the `addressBarView` doc comment). This zero-size marker view walks up from its own
/// AppKit view to `window.toolbar.items`, finds the one `NSToolbarItem` whose `.view` subtree
/// contains it (i.e. the address bar's own item — every other item is left untouched), and — on
/// every window resize — recomputes and forces its exact width so it fills the space the fixed
/// `.navigation`/`.primaryAction` groups don't use (see `applyFlexibleSizing` for why this
/// recompute-and-force strategy replaced a simpler min/max-range attempt). This is the same
/// "reach into `window.toolbar` from an embedded `NSViewRepresentable`" technique
/// `ToolbarBorderFix` above already established for this toolbar.
private struct FlexibleToolbarItemBridge: NSViewRepresentable {
    final class Coordinator {
        var resizeObserver: NSObjectProtocol?
    }

    func makeCoordinator() -> Coordinator { Coordinator() }

    func makeNSView(context: Context) -> NSView {
        let view = NSView(frame: .zero)
        DispatchQueue.main.async { [coordinator = context.coordinator, weak view] in
            guard let view else { return }
            applyFlexibleSizing(from: view)
            guard coordinator.resizeObserver == nil, let win = view.window else { return }
            coordinator.resizeObserver = NotificationCenter.default.addObserver(
                forName: NSWindow.didResizeNotification, object: win, queue: .main
            ) { [weak view] _ in
                guard let view else { return }
                applyFlexibleSizing(from: view)
                // Re-apply once more shortly after: an abrupt resize (zoom button, window
                // restore, programmatic jump) can still be mid-layout when this notification
                // fires; a second pass once things settle catches what the first one missed.
                DispatchQueue.main.asyncAfter(deadline: .now() + 0.05) { [weak view] in
                    guard let view else { return }
                    applyFlexibleSizing(from: view)
                }
            }
        }
        return view
    }

    func updateNSView(_ nsView: NSView, context: Context) {
        applyFlexibleSizing(from: nsView)
    }

    static func dismantleNSView(_ nsView: NSView, coordinator: Coordinator) {
        if let observer = coordinator.resizeObserver {
            NotificationCenter.default.removeObserver(observer)
        }
    }

    /// A prior attempt (see address-bar-toolbar-layout fix.md, first round) set a
    /// `minSize`/`maxSize` *range* and hoped AppKit's toolbar layout would interpolate within
    /// it. Real-machine measurement (`screencapture` + pixel analysis at 900pt and 1400pt
    /// window widths) proved that wrong: AppKit treated `minSize` as a *fixed* size — the
    /// address bar rendered at ~150pt in both cases, matching `minSize.width` almost exactly,
    /// never approaching `maxSize`. This version leans into that observed behavior instead of
    /// fighting it: on every window resize, it computes the exact width the address bar should
    /// have right now (window width minus every other toolbar item's measured width minus an
    /// inter-item-spacing allowance) and sets `minSize == maxSize == that value`, forcing a
    /// fresh exact size each time rather than declaring a range.
    private func applyFlexibleSizing(from markerView: NSView) {
        guard let win = markerView.window, let toolbar = win.toolbar else { return }
        guard let myItem = toolbar.items.first(where: { item in
            guard let v = item.view else { return false }
            return contains(ancestor: v, descendant: markerView)
        }) else { return }

        let otherItemsWidth = toolbar.items
            .filter { $0 !== myItem }
            .reduce(CGFloat(0)) { total, item in
                let fitting = item.view?.fittingSize.width ?? 0
                let width = fitting > 0 ? fitting : max(item.view?.frame.width ?? 0, 28)
                return total + width
            }
        // NSToolbar doesn't expose its own leading/trailing insets or inter-item spacing via
        // public API; this allowance was tuned against real measurements (see fix.md) rather
        // than derived from documentation.
        let spacingAllowance: CGFloat = CGFloat(max(toolbar.items.count - 1, 0)) * 8 + 24
        let rawDesired = win.frame.width - otherItemsWidth - spacingAllowance
        // Safety cap: `otherItemsWidth` can be underestimated (an item not yet laid out
        // reports a 0/tiny fittingSize), which previously produced a wildly oversized
        // `desiredWidth` and made AppKit give up and collapse the *entire* toolbar —
        // including the fixed `.navigation` group — into the overflow chevron. Never ask
        // for more than 55% of the window's width, regardless of the raw computation.
        let desiredWidth = max(160, min(rawDesired, win.frame.width * 0.55))
        let height = myItem.minSize.height > 0 ? myItem.minSize.height : 28

        myItem.minSize = NSSize(width: desiredWidth, height: height)
        myItem.maxSize = NSSize(width: desiredWidth, height: height)
        // Abrupt, non-incremental resizes (the green zoom button, window restore, or a
        // programmatic jump) can leave the toolbar's own layout pass mid-flight when this
        // notification fires, unlike a live drag's many small steps — nudge it to redo layout
        // now that the sizes are set, rather than leaving it on a stale computation.
        toolbar.validateVisibleItems()
    }

    private func contains(ancestor: NSView, descendant: NSView) -> Bool {
        var current: NSView? = descendant
        while let c = current {
            if c === ancestor { return true }
            current = c.superview
        }
        return false
    }
}

private struct SidebarResizeHandle: View {
    @Binding var sidebarWidth: CGFloat

    private let minWidth: CGFloat = 160
    private let maxWidth: CGFloat = 360
    @State private var dragStartWidth: CGFloat = 0

    var body: some View {
            Color(NSColor.windowBackgroundColor)
            .frame(width: 8)
            .contentShape(Rectangle())
            .overlay(alignment: .leading) {
                Color(NSColor.separatorColor)
                .frame(width: 1)
            }
            .onHover { inside in
                if inside { NSCursor.resizeLeftRight.push() } else { NSCursor.pop() }
            }
            .gesture(
                DragGesture(minimumDistance: 1, coordinateSpace: .global)
                    .onChanged { value in
                        // Capture width at drag start only on the first event
                        if dragStartWidth == 0 { dragStartWidth = sidebarWidth }
                        let newWidth = dragStartWidth + value.translation.width
                        sidebarWidth = min(max(newWidth, minWidth), maxWidth)
                    }
                    .onEnded { value in
                        let newWidth = dragStartWidth + value.translation.width
                        sidebarWidth = min(max(newWidth, minWidth), maxWidth)
                        dragStartWidth = 0
                    }
            )
    }
}

// MARK: - Sidebar

struct SidebarView: View {
    let onOpenFolder: () -> Void
    let savedFolders: [SavedFolder]
    let selectedFolderID: PersistentIdentifier?
    let indexingLocationIDs: Set<PersistentIdentifier>
    let onSelectFolder: (SavedFolder) -> Void
    let onMove: ([URL], URL) -> Void
    let onRemoveFolder: (SavedFolder) -> Void
    let onRefreshIndex: (SavedFolder) -> Void
    @EnvironmentObject private var appLanguage: AppLanguageStore

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
            // ── Saved locations header + add button ───────────────
            HStack(spacing: 0) {
                Text(appLanguage.text(.location))
                    .font(.caption)
                    .fontWeight(.semibold)
                    .foregroundStyle(.secondary)
                Spacer()
                Button(action: onOpenFolder) {
                    Image(systemName: "plus")
                        .font(.system(size: 11, weight: .semibold))
                        .frame(width: 22, height: 22)
                        .contentShape(Rectangle())
                }
                .buttonStyle(.plain)
                .foregroundStyle(.secondary)
                .focusable(false)
                .help(appLanguage.text(.addFolder))
            }
            .padding(.horizontal, 14)
            .padding(.top, 14)
            .padding(.bottom, 4)

            // ── Saved locations list ──────────────────────────────
            ScrollView(.vertical, showsIndicators: false) {
                VStack(spacing: 1) {
                    if savedFolders.isEmpty {
                        Text(appLanguage.text(.clickPlusToAddFolder))
                            .font(.caption)
                            .foregroundStyle(.tertiary)
                            .frame(maxWidth: .infinity, alignment: .leading)
                            .padding(.horizontal, 14)
                            .padding(.vertical, 6)
                    } else {
                        ForEach(savedFolders) { folder in
                            SidebarFolderRow(
                                folder: folder,
                                isSelected: folder.id == selectedFolderID,
                                isIndexing: indexingLocationIDs.contains(folder.id),
                                onTap: { onSelectFolder(folder) },
                                onMove: onMove,
                                onRemove: onRemoveFolder,
                                onRefreshIndex: onRefreshIndex
                            )
                        }
                    }
                }
                .padding(.horizontal, 8)
                .padding(.bottom, 8)
            }

            Spacer()
        }
        // No explicit right border — handled by the Divider in PSMainPage
        .background(Color(NSColor.controlBackgroundColor))
    }
}

// MARK: - Sidebar Folder Row

struct SidebarFolderRow: View {
    let folder: SavedFolder
    let isSelected: Bool
    let isIndexing: Bool
    let onTap: () -> Void
    let onMove: ([URL], URL) -> Void
    let onRemove: (SavedFolder) -> Void
    let onRefreshIndex: (SavedFolder) -> Void

    @State private var isHovered = false
    @State private var isDropTargeted = false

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
            if isIndexing {
                ProgressView()
                    .controlSize(.small)
            }
        }
        .padding(.horizontal, 8)
        .padding(.vertical, 5)
        .background(
            RoundedRectangle(cornerRadius: 5)
                .fill(
                    isDropTargeted
                        ? Color.accentColor.opacity(0.3)
                        : isSelected
                            ? Color.accentColor.opacity(0.18)
                            : (isHovered ? Color.secondary.opacity(0.08) : Color.clear)
                )
        )
        .onHover { isHovered = $0 }
        .onTapGesture { onTap() }
        .dropDestination(for: URL.self, action: { urls, _ in
            onMove(urls, URL(fileURLWithPath: folder.path))
            return true
        }, isTargeted: { isDropTargeted = $0 })
        .contextMenu {
            Button("Remove Location") { onRemove(folder) }
            Button("Refresh Location Index") { onRefreshIndex(folder) }
        }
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
    let onMove: ([URL], URL) -> Void
    @EnvironmentObject private var appLanguage: AppLanguageStore

    let columns = [GridItem(.adaptive(minimum: 80, maximum: 110), spacing: 12)]

    var body: some View {
        Group {
            if fileItems.isEmpty {
                VStack(spacing: 12) {
                    Image(systemName: currentDirectory == nil ? "folder" : "folder.open")
                        .font(.system(size: 56))
                        .foregroundStyle(.secondary)
                    Text(currentDirectory == nil ? appLanguage.text(.openFolderFromSidebar) : appLanguage.text(.folderIsEmpty))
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
                                    onRename: onRename,
                                    onMove: onMove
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
                        onRename: onRename,
                        onMove: onMove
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
    let onMove: ([URL], URL) -> Void
    @EnvironmentObject private var appLanguage: AppLanguageStore

    @State private var thumbnail: NSImage? = nil
    @State private var isHovered = false
    @State private var isDropTargeted = false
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
        .background(
            (item.isDirectory && isDropTargeted) ? Color.accentColor.opacity(0.25) :
            isHovered ? Color.accentColor.opacity(0.12) : Color.clear,
            in: RoundedRectangle(cornerRadius: 7)
        )
        .onHover { isHovered = $0 }
        .draggable(item.url)
        .dropDestination(for: URL.self, action: { urls, _ in
            guard item.isDirectory else { return false }
            onMove(urls, item.url)
            return true
        }, isTargeted: { isDropTargeted = $0 })
        .onTapGesture(count: 2) {
            guard !isRenaming else { return }
            if item.isDirectory { onNavigateInto(item.url) } else { onOpenFile(item.url) }
        }
        .contextMenu {
            Button(appLanguage.text(.rename)) { editingName = item.name; isRenaming = true }
            Divider()
            Button(appLanguage.text(.delete), role: .destructive) { showDeleteConfirm = true }
        }
        .alert(appLanguage.text(.confirmDelete), isPresented: $showDeleteConfirm) {
            Button(appLanguage.text(.delete), role: .destructive) { onDelete(item) }
            Button(appLanguage.text(.cancel), role: .cancel) {}
        } message: {
            Text(appLanguage.deletePrompt(item.name))
        }
        .alert(appLanguage.text(.changeExtension), isPresented: Binding(
            get: { pendingNewName != nil },
            set: { if !$0 { pendingNewName = nil } }
        )) {
            Button(appLanguage.text(.confirmChangeExtension)) {
                if let n = pendingNewName { onRename(item, n) }
                pendingNewName = nil
            }
            Button(appLanguage.text(.cancel), role: .cancel) { pendingNewName = nil }
        } message: {
            Text(appLanguage.text(.extensionChangeWarning))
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

// MARK: - File List Header (Finder-style column header)

struct FileListHeaderView: View {
    @EnvironmentObject private var columnLayout: ListColumnLayout

    var body: some View {
        HStack(spacing: 0) {
            headerLabel(.name, width: columnLayout.nameWidth)
            ColumnResizeHandle(width: $columnLayout.nameWidth, range: ListColumnLayout.nameWidthRange)
            headerLabel(.size, width: columnLayout.sizeWidth)
            ColumnResizeHandle(width: $columnLayout.sizeWidth, range: ListColumnLayout.sizeWidthRange)
            headerLabel(.modified, width: columnLayout.modifiedWidth)
            ColumnResizeHandle(width: $columnLayout.modifiedWidth, range: ListColumnLayout.modifiedWidthRange)
            headerLabel(.kind, width: columnLayout.kindWidth)

            Spacer(minLength: 0)
        }
        .frame(height: 24)
        .background(Color(NSColor.controlBackgroundColor))
        .overlay(alignment: .bottom) { Divider() }
    }

    @ViewBuilder
    private func headerLabel(_ column: ColumnKey, width: CGFloat) -> some View {
        let isSorted = columnLayout.sortColumn == column
        HStack(spacing: 2) {
            Text(column.title)
                .font(.system(size: 11, weight: isSorted ? .bold : .regular))
                .lineLimit(1)
            if isSorted {
                Image(systemName: columnLayout.sortAscending ? "chevron.up" : "chevron.down")
                    .font(.system(size: 9, weight: .bold))
            }
        }
        .foregroundStyle(.secondary)
        .frame(width: width, alignment: .leading)
        .contentShape(Rectangle())
        .onTapGesture { columnLayout.selectSortColumn(column) }
    }
}

// Draggable divider between two list-view header columns — mirrors SidebarResizeHandle's
// drag/cursor behaviour, clamped to the given column's min/max width.
private struct ColumnResizeHandle: View {
    @Binding var width: CGFloat
    let range: ClosedRange<CGFloat>

    @State private var dragStartWidth: CGFloat = 0

    var body: some View {
        Color.clear
            .frame(width: listColumnGap, height: 24)
            .contentShape(Rectangle())
            .overlay {
                Color(NSColor.separatorColor).frame(width: 1, height: 12)
            }
            .onHover { inside in
                if inside { NSCursor.resizeLeftRight.push() } else { NSCursor.pop() }
            }
            .gesture(
                DragGesture(minimumDistance: 1, coordinateSpace: .global)
                    .onChanged { value in
                        if dragStartWidth == 0 { dragStartWidth = width }
                        let newWidth = dragStartWidth + value.translation.width
                        width = min(max(newWidth, range.lowerBound), range.upperBound)
                    }
                    .onEnded { value in
                        let newWidth = dragStartWidth + value.translation.width
                        width = min(max(newWidth, range.lowerBound), range.upperBound)
                        dragStartWidth = 0
                    }
            )
    }
}

struct FileTreeView: View {
    let fileItems: [FileItem]
    let currentDirectory: URL?
    let onNavigateInto: (URL) -> Void
    let onOpenFile: (URL) -> Void
    let onDelete: (FileItem) -> Void
    let onRename: (FileItem, String) -> Void
    let onMove: ([URL], URL) -> Void

    @State private var expandedPaths: Set<String> = []
    @StateObject private var columnLayout = ListColumnLayout()

    private var sortedItems: [FileItem] {
        sortedFileItems(fileItems, by: columnLayout.sortColumn, ascending: columnLayout.sortAscending)
    }

    var body: some View {
        VStack(spacing: 0) {
            FileListHeaderView()
            ScrollView {
                LazyVStack(spacing: 0) {
                    ForEach(sortedItems) { item in
                        FileTreeNode(
                            item: item,
                            level: 0,
                            expandedPaths: $expandedPaths,
                            onNavigateInto: onNavigateInto,
                            onOpenFile: onOpenFile,
                            onDelete: onDelete,
                            onRename: onRename,
                            onMove: onMove
                        )
                        Divider().padding(.leading, 36)
                    }
                }
                .padding(.vertical, 4)
            }
        }
        .environmentObject(columnLayout)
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
    let onMove: ([URL], URL) -> Void
    @EnvironmentObject private var appLanguage: AppLanguageStore

    @State private var children: [FileItem] = []
    @State private var isHovered = false
    @State private var isDropTargeted = false
    @State private var isRenaming = false
    @State private var editingName = ""
    @State private var showDeleteConfirm = false
    @State private var pendingNewName: String? = nil
    @FocusState private var nameFocused: Bool

    private var indentation: CGFloat { 8 + CGFloat(level) * 20 }
    private var isExpanded: Bool { expandedPaths.contains(item.url.path) }

    @EnvironmentObject private var columnLayout: ListColumnLayout

    var body: some View {
        VStack(spacing: 0) {
            HStack(spacing: 0) {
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
                }
                .frame(width: columnLayout.nameWidth, alignment: .leading)
                .clipped()
                Color.clear.frame(width: listColumnGap)
                Text(item.formattedSize)
                    .font(.system(size: 12))
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
                    .frame(width: columnLayout.sizeWidth, alignment: .leading)
                Color.clear.frame(width: listColumnGap)
                Text(item.formattedModificationDate)
                    .font(.system(size: 12))
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
                    .frame(width: columnLayout.modifiedWidth, alignment: .leading)
                Color.clear.frame(width: listColumnGap)
                Text(item.displayTypeDescription)
                    .font(.system(size: 12))
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
                    .truncationMode(.tail)
                    .frame(width: columnLayout.kindWidth, alignment: .leading)
                Spacer(minLength: 0)
            }
            .frame(height: 28)
            .background(
                (item.isDirectory && isDropTargeted) ? Color.accentColor.opacity(0.2) :
                isHovered ? Color.accentColor.opacity(0.08) : Color.clear
            )
            .onHover { isHovered = $0 }
            .draggable(item.url)
            .dropDestination(for: URL.self, action: { urls, _ in
                guard item.isDirectory else { return false }
                onMove(urls, item.url)
                return true
            }, isTargeted: { isDropTargeted = $0 })
            .onTapGesture(count: 2) {
                guard !isRenaming else { return }
                if item.isDirectory { onNavigateInto(item.url) } else { onOpenFile(item.url) }
            }
            .contextMenu {
                Button(appLanguage.text(.rename)) { editingName = item.name; isRenaming = true }
                Divider()
                Button(appLanguage.text(.delete), role: .destructive) { showDeleteConfirm = true }
            }
            .alert(appLanguage.text(.confirmDelete), isPresented: $showDeleteConfirm) {
                Button(appLanguage.text(.delete), role: .destructive) { onDelete(item) }
                Button(appLanguage.text(.cancel), role: .cancel) {}
            } message: {
                Text(appLanguage.deletePrompt(item.name))
            }
            .alert(appLanguage.text(.changeExtension), isPresented: Binding(
                get: { pendingNewName != nil },
                set: { if !$0 { pendingNewName = nil } }
            )) {
                Button(appLanguage.text(.confirmChangeExtension)) {
                    if let n = pendingNewName { onRename(item, n) }
                    pendingNewName = nil
                }
                Button(appLanguage.text(.cancel), role: .cancel) { pendingNewName = nil }
            } message: {
                Text(appLanguage.text(.extensionChangeWarning))
            }

            if isExpanded && item.isDirectory {
                if children.isEmpty {
                    Color.clear
                        .onAppear { loadChildren() }
                } else if children.isEmpty {
                    HStack {
                        Spacer().frame(width: indentation + 36)
                        Text(appLanguage.text(.emptyFolder))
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
                                onRename: onRename,
                                onMove: onMove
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
        let resourceKeys: [URLResourceKey] = [
            .isDirectoryKey, .fileSizeKey, .contentModificationDateKey, .localizedTypeDescriptionKey
        ]
        children = contents.map { fileURL in
            let values = try? fileURL.resourceValues(forKeys: Set(resourceKeys))
            return FileItem(
                url: fileURL,
                name: fileURL.lastPathComponent,
                isDirectory: values?.isDirectory ?? false,
                icon: NSWorkspace.shared.icon(forFile: fileURL.path),
                fileSize: values?.fileSize.map(Int64.init),
                modificationDate: values?.contentModificationDate,
                typeDescription: values?.localizedTypeDescription ?? ""
            )
        }
        children = sortedFileItems(children, by: columnLayout.sortColumn, ascending: columnLayout.sortAscending)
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
    @Binding var lexer: ScintillaLexer
    @EnvironmentObject private var appLanguage: AppLanguageStore

    @State private var content: String = ""
    @State private var loadError = false

    var body: some View {
        Group {
            if loadError {
                VStack(spacing: 10) {
                    Image(systemName: "exclamationmark.triangle")
                        .font(.system(size: 40))
                        .foregroundStyle(.secondary)
                    Text(appLanguage.text(.unableToReadFile))
                        .foregroundStyle(.secondary)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            } else {
                ScintillaEditorView(
                    text: .constant(content),
                    isReadOnly: true,
                    lexer: lexer
                )
            }
        }
        .background(Color(NSColor.windowBackgroundColor))
        .onAppear { loadContent() }
        .onChange(of: url) { _, _ in loadContent() }
    }

    private func loadContent() {
        loadError = false
        if let text = try? String(contentsOf: url, encoding: .utf8) {
            content = text
        } else if let text = try? String(contentsOf: url, encoding: .isoLatin1) {
            content = text
        } else {
            loadError = true
        }
    }
}

// MARK: - Text File Edit

struct TextFileEditView: View {
    let url: URL
    @Binding var isDirty: Bool
    @Binding var lexer: ScintillaLexer
    @EnvironmentObject private var appLanguage: AppLanguageStore

    @State private var content: String = ""
    @State private var loadError = false
    @State private var isSaving = false

    var body: some View {
        Group {
            if loadError {
                VStack(spacing: 10) {
                    Image(systemName: "exclamationmark.triangle")
                        .font(.system(size: 40))
                        .foregroundStyle(.secondary)
                    Text(appLanguage.text(.unableToReadFile))
                        .foregroundStyle(.secondary)
                }
                .frame(maxWidth: .infinity, maxHeight: .infinity)
            } else {
                ScintillaEditorView(
                    text: $content,
                    isReadOnly: false,
                    lexer: lexer,
                    onTextChange: { _ in isDirty = true }
                )
            }
        }
        .background(Color(NSColor.windowBackgroundColor))
        .onAppear { loadContent() }
        .onChange(of: url) { _, _ in loadContent() }
        .toolbar {
            ToolbarItemGroup(placement: .primaryAction) {
                if isDirty {
                    Button(action: saveContent) {
                        if isSaving {
                            ProgressView().controlSize(.small)
                        } else {
                            Image(systemName: "square.and.arrow.down")
                        }
                    }
                    .help("Save File")
                    .disabled(isSaving)
                }
            }
        }
    }

    private func loadContent() {
        isDirty = false
        if let text = try? String(contentsOf: url, encoding: .utf8) {
            content = text
        } else if let text = try? String(contentsOf: url, encoding: .isoLatin1) {
            content = text
        } else {
            loadError = true
        }
    }

    private func saveContent() {
        isSaving = true
        let contentToSave = content
        DispatchQueue.global(qos: .userInitiated).async {
            let result = (try? contentToSave.write(to: url, atomically: true, encoding: .utf8)) != nil
            DispatchQueue.main.async {
                isSaving = false
                if result { isDirty = false }
            }
        }
    }
}

// MARK: - Image File Preview

struct ImageFilePreviewView: View {
    let url: URL
    @EnvironmentObject private var appLanguage: AppLanguageStore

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
                    Text(appLanguage.text(.unableToLoadImage))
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
    @EnvironmentObject private var appLanguage: AppLanguageStore

    var body: some View {
        HStack(spacing: 10) {
            if let path = currentPath {
                Image(systemName: statusIcon(for: path))
                    .foregroundStyle(.secondary)
                    .font(.footnote)
                Text(path.path)
                    .font(.footnote)
                    .foregroundStyle(.secondary)
                    .lineLimit(1)
                    .truncationMode(.middle)
                    .textSelection(.enabled)
            } else {
                Text(appLanguage.text(.noDirectorySelected))
                    .font(.footnote)
                    .foregroundStyle(.tertiary)
            }
            Spacer()
        }
        .padding(.horizontal, 12)
        .padding(.vertical, 9)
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
