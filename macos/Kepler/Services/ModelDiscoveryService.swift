import Foundation

enum ModelDiscoveryService {
    // Returns .gguf files by probing directories in priority order:
    //  1. Process working directory / models  (Xcode dev run, always accessible)
    //  2. ~/.cache/models  (requires temporary-exception entitlement)
    //  3. ~/.local/models  (requires temporary-exception entitlement)
    //  4. ~/Library/Application Support/Kepler/models  (app container, always accessible)
    //  5. <AppBundle>/models  (bundled models)
    // Duplicates (same filename) are suppressed: first match wins.
    static func availableModels() -> [URL] {
        var results: [URL] = []
        var seen = Set<String>()

        func append(_ urls: [URL]) {
            for url in urls where seen.insert(url.lastPathComponent).inserted {
                results.append(url)
            }
        }

        // 1. Working directory (accessible in dev; sandboxed release cwd is typically /)
        let cwd = URL(fileURLWithPath: FileManager.default.currentDirectoryPath, isDirectory: true)
        append(ggufFiles(in: cwd.appendingPathComponent("models")))

        // 2 & 3. Home-relative paths covered by temporary-exception entitlement
        let home = FileManager.default.homeDirectoryForCurrentUser
        append(ggufFiles(in: home.appendingPathComponent(".cache/models")))
        append(ggufFiles(in: home.appendingPathComponent(".local/models")))

        // 4. App container (always sandbox-accessible)
        if let appSupport = FileManager.default.urls(
            for: .applicationSupportDirectory, in: .userDomainMask
        ).first {
            append(ggufFiles(in: appSupport.appendingPathComponent("Kepler/models")))
        }

        // 5. App bundle (Xcode dev run with bundled model)
        append(ggufFiles(in: URL(fileURLWithPath: Bundle.main.bundlePath)
            .appendingPathComponent("models")))

        return results
    }

    // Returns user-selected model paths persisted as security-scoped bookmarks.
    static func userSelectedModelPaths() -> [URL] {
        guard let data = UserDefaults.standard.array(forKey: bookmarkKey) as? [Data] else {
            return []
        }
        return data.compactMap { bookmarkData in
            var isStale = false
            guard let url = try? URL(
                resolvingBookmarkData: bookmarkData,
                options: .withSecurityScope,
                relativeTo: nil,
                bookmarkDataIsStale: &isStale
            ), url.startAccessingSecurityScopedResource() else { return nil }
            return url
        }
    }

    private static let bookmarkKey = "kepler.model.bookmarks"

    private static func ggufFiles(in directory: URL) -> [URL] {
        guard let items = try? FileManager.default.contentsOfDirectory(
            at: directory,
            includingPropertiesForKeys: nil,
            options: .skipsHiddenFiles
        ) else { return [] }
        return items.filter { $0.pathExtension.lowercased() == "gguf" }
    }
}
