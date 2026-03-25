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

// MARK: - Main Page

struct PSMainPage: View {
    @Environment(\.modelContext) private var modelContext
    @EnvironmentObject var router: Router

    @State private var rootDirectory: URL? = nil
    @State private var currentDirectory: URL? = nil
    @State private var fileItems: [FileItem] = []
    @State private var panelState: RightPanelState = .directory

    // Browser-style navigation history
    @State private var history: [URL] = []
    @State private var historyIndex: Int = -1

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

    var body: some View {
        VStack(spacing: 0) {
            // Full-width top toolbar
            TopToolbarView(
                panelState: panelState,
                canGoBack: canGoBack,
                canGoForward: canGoForward,
                canGoUp: canGoUp,
                onBack: goBack,
                onForward: goForward,
                onUp: goUp,
                onReturnToDirectory: backToDirectory
            )

            if case .directory = panelState {
                HSplitView {
                    SidebarView(onOpenFolder: openFolder, rootDirectory: rootDirectory)
                        .frame(minWidth: 200, idealWidth: 220, maxWidth: 280)

                    ContentAreaView(
                        fileItems: fileItems,
                        currentDirectory: currentDirectory,
                        onNavigateInto: navigateInto,
                        onOpenFile: openFile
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
    }

    @ViewBuilder
    private var rightPanel: some View {
        switch panelState {
        case .directory:
            ContentAreaView(
                fileItems: fileItems,
                currentDirectory: currentDirectory,
                onNavigateInto: navigateInto,
                onOpenFile: openFile
            )
        case .textPreview(let url):
            TextFilePreviewView(url: url)
        case .imagePreview(let url):
            ImageFilePreviewView(url: url)
        }
    }

    // MARK: Actions

    private func openFolder() {
        let panel = NSOpenPanel()
        panel.allowsMultipleSelection = false
        panel.canChooseDirectories = true
        panel.canChooseFiles = false
        panel.showsHiddenFiles = false
        panel.message = "请选择一个文件夹"
        panel.prompt = "打开"

        if panel.runModal() == .OK, let url = panel.url {
            rootDirectory = url
            navigateInto(url)
        }
    }

    private func navigateInto(_ url: URL) {
        // Truncate any forward history when navigating to a new location
        if historyIndex < history.count - 1 {
            history = Array(history.prefix(historyIndex + 1))
        }
        history.append(url)
        historyIndex = history.count - 1
        currentDirectory = url
        panelState = .directory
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
            options: .skipsHiddenFiles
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
        .sorted { a, b in
            if a.isDirectory != b.isDirectory { return a.isDirectory }
            return a.name.localizedCaseInsensitiveCompare(b.name) == .orderedAscending
        }

        // Batch-enqueue thumbnail generation for every image file in this directory.
        // The service skips files that are already cached or in-flight.
        let imageURLs = fileItems
            .filter { !$0.isDirectory && imageExtensions.contains($0.url.pathExtension.lowercased()) }
            .map(\.url)
        ThumbnailService.shared.enqueue(contentsOf: imageURLs)
    }
}

// MARK: - Top Toolbar

struct TopToolbarView: View {
    let panelState: RightPanelState
    let canGoBack: Bool
    let canGoForward: Bool
    let canGoUp: Bool
    let onBack: () -> Void
    let onForward: () -> Void
    let onUp: () -> Void
    let onReturnToDirectory: () -> Void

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

// MARK: - Sidebar

struct SidebarView: View {
    let onOpenFolder: () -> Void
    let rootDirectory: URL?

    var body: some View {
        VStack(alignment: .leading, spacing: 0) {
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

            Divider().padding(.vertical, 10)

            if let dir = rootDirectory {
                VStack(alignment: .leading, spacing: 4) {
                    Text("根目录")
                        .font(.caption)
                        .foregroundStyle(.secondary)
                        .padding(.horizontal, 12)

                    HStack(spacing: 6) {
                        Image(systemName: "folder.fill")
                            .foregroundStyle(.yellow)
                        Text(dir.lastPathComponent)
                            .font(.caption)
                            .lineLimit(1)
                            .truncationMode(.middle)
                    }
                    .padding(.horizontal, 12)
                    .padding(.vertical, 4)
                }
            }

            Spacer()
        }
        .background(Color(NSColor.controlBackgroundColor))
    }
}

// MARK: - Content Area (Directory Grid)

struct ContentAreaView: View {
    let fileItems: [FileItem]
    let currentDirectory: URL?
    let onNavigateInto: (URL) -> Void
    let onOpenFile: (URL) -> Void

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
                ScrollView {
                    LazyVGrid(columns: columns, spacing: 16) {
                        ForEach(fileItems) { item in
                            FileItemView(
                                item: item,
                                onNavigateInto: onNavigateInto,
                                onOpenFile: onOpenFile
                            )
                        }
                    }
                    .padding(20)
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

    @State private var thumbnail: NSImage? = nil
    @State private var isHovered = false

    private var isImage: Bool {
        imageExtensions.contains(item.url.pathExtension.lowercased())
    }

    var body: some View {
        VStack(spacing: 6) {
            ZStack {
                if let thumb = thumbnail {
                    // Cached thumbnail ready
                    Image(nsImage: thumb)
                        .resizable()
                        .scaledToFill()
                        .frame(width: 56, height: 56)
                        .clipShape(RoundedRectangle(cornerRadius: 4))
                } else if isImage {
                    // Image file but thumbnail not yet generated — show spinner
                    ZStack {
                        RoundedRectangle(cornerRadius: 4)
                            .fill(Color.secondary.opacity(0.08))
                        SpinnerView()
                            .frame(width: 18, height: 18)
                    }
                    .frame(width: 56, height: 56)
                } else {
                    // Non-image file: use system icon
                    Image(nsImage: item.icon)
                        .resizable()
                        .scaledToFit()
                        .frame(width: 56, height: 56)
                }
            }
            .frame(width: 56, height: 56)

            Text(item.name)
                .font(.caption)
                .lineLimit(2)
                .multilineTextAlignment(.center)
                .frame(maxWidth: 90)
        }
        .padding(8)
        .background(isHovered ? Color.accentColor.opacity(0.12) : Color.clear)
        .cornerRadius(7)
        .onHover { isHovered = $0 }
        .onTapGesture(count: 2) {
            if item.isDirectory {
                onNavigateInto(item.url)
            } else {
                onOpenFile(item.url)
            }
        }
        // On appear: hit the in-memory cache immediately (covers revisiting a directory)
        .onAppear {
            guard isImage else { return }
            thumbnail = ThumbnailService.shared.thumbnail(for: item.url)
        }
        // Receive precise per-URL notification posted by ThumbnailService
        .onReceive(
            NotificationCenter.default.publisher(for: .thumbnailReady)
                .filter { ($0.userInfo?[ThumbnailService.userInfoURLKey] as? URL) == item.url }
        ) { _ in
            thumbnail = ThumbnailService.shared.thumbnail(for: item.url)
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
