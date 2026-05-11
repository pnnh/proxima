import Foundation

enum ModelDiscoveryService {
    // Returns .gguf files from sandbox-accessible directories.
    // - ~/Library/Application Support/Kepler/models (app container, always accessible)
    // - Bundle.main.bundlePath/models (Xcode dev run)
    // Does NOT scan ~/.cache/models — outside sandbox without explicit permission.
    static func availableModels() -> [URL] {
        var results: [URL] = []

        if let appSupport = FileManager.default.urls(
            for: .applicationSupportDirectory, in: .userDomainMask
        ).first {
            let containerModels = appSupport
                .appendingPathComponent("Kepler")
                .appendingPathComponent("models")
            results += ggufFiles(in: containerModels)
        }

        let bundleModels = URL(fileURLWithPath: Bundle.main.bundlePath)
            .appendingPathComponent("models")
        results += ggufFiles(in: bundleModels)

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
