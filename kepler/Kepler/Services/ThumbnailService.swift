import AppKit
import CryptoKit
import ImageIO
import MTGravity
import UniformTypeIdentifiers

// MARK: - Notification

extension Notification.Name {
    /// Posted on the main thread when a thumbnail finishes generating.
    /// `userInfo[ThumbnailService.userInfoURLKey]` contains the source image `URL`.
    static let thumbnailReady = Notification.Name("com.kepler.thumbnailReady")
}

// MARK: - ThumbnailService

/// Long-lived singleton that generates image thumbnails on a persistent
/// background OperationQueue and caches them to disk.
///
/// Cache key  : SHA-256 hex of the full file path
/// Cache path : <tmp>/KeplerThumbs/<hash>.png
/// Concurrency: 3 background workers; NSCache + NSLock for thread safety
final class ThumbnailService: @unchecked Sendable {

    static let shared = ThumbnailService()

    /// Key for the source `URL` in a `thumbnailReady` notification's `userInfo`.
    static let userInfoURLKey = "url"

    // MARK: - In-memory cache

    /// Thread-safe; auto-evicts under system memory pressure.
    private let memCache: NSCache<NSURL, NSImage> = {
        let c = NSCache<NSURL, NSImage>()
        c.countLimit = 500
        return c
    }()

    // MARK: - Scheduling state (guarded by `lock`)

    private let lock     = NSLock()
    private var inFlight = Set<URL>()
    /// Permanently failed URLs (corrupt / unreadable); never retried.
    private var failed   = Set<URL>()

    // MARK: - Disk cache

    private let cacheDir: URL

    // MARK: - ImageIO options (static — identical for every call)

    private nonisolated(unsafe) static let thumbnailOptions: [CFString: Any] = [
        kCGImageSourceThumbnailMaxPixelSize:          120,
        kCGImageSourceCreateThumbnailFromImageAlways: true,
        kCGImageSourceCreateThumbnailWithTransform:   true,   // respect EXIF rotation
        kCGImageSourceShouldCacheImmediately:         false   // we manage our own cache
    ]

    // MARK: - Persistent background queue

    private let queue: OperationQueue = {
        let q = OperationQueue()
        q.name = "com.kepler.thumbnails"
        q.maxConcurrentOperationCount = 3
        q.qualityOfService = .background
        return q
    }()

    // MARK: - Init

    private init() {
        cacheDir = FileManager.default.temporaryDirectory
            .appendingPathComponent("KeplerThumbs", isDirectory: true)
        try? FileManager.default.createDirectory(
            at: cacheDir, withIntermediateDirectories: true)
    }

    // MARK: - Public API

    /// Returns the in-memory cached thumbnail synchronously, or `nil` if not yet ready.
    /// Thread-safe (NSCache handles its own synchronisation).
    func thumbnail(for url: URL) -> NSImage? {
        memCache.object(forKey: url as NSURL)
    }

    /// Enqueue thumbnail generation for a batch of image URLs.
    /// Already-cached, in-flight, or permanently-failed URLs are silently skipped.
    func enqueue(contentsOf urls: [URL]) {
        for url in urls { schedule(url) }
    }

    // MARK: - Private

    private func schedule(_ url: URL) {
        // Fast-path: already in NSCache (thread-safe read, no lock needed)
        guard memCache.object(forKey: url as NSURL) == nil else { return }

        lock.lock()
        let skip = inFlight.contains(url) || failed.contains(url)
        if !skip { inFlight.insert(url) }
        lock.unlock()
        guard !skip else { return }

        queue.addOperation { [weak self] in
            guard let self else { return }

            if let image = self.generateThumbnail(for: url) {
                // Success: store in cache and notify observers
                self.memCache.setObject(image, forKey: url as NSURL)
                self.lock.lock()
                self.inFlight.remove(url)
                self.lock.unlock()
                DispatchQueue.main.async {
                    NotificationCenter.default.post(
                        name: .thumbnailReady,
                        object: nil,
                        userInfo: [ThumbnailService.userInfoURLKey: url]
                    )
                }
            } else {
                // Permanent failure: record so we never retry this file
                self.lock.lock()
                self.inFlight.remove(url)
                self.failed.insert(url)
                self.lock.unlock()
            }
        }
    }

    // MARK: - Thumbnail generation (runs on background thread)

    private func diskCacheURL(for url: URL) -> URL {
        let digest = SHA256.hash(data: Data(url.path.utf8))
        let hex    = digest.map { String(format: "%02x", $0) }.joined()
        return cacheDir.appendingPathComponent(hex + ".png")
    }

    /// Loads from disk cache if present, otherwise generates via ImageIO (raster)
    /// or the C++ lunasvg bridge (SVG) and persists the result.
    private func generateThumbnail(for url: URL) -> NSImage? {
        let diskURL = diskCacheURL(for: url)

        // ── 1. Disk cache hit (attempt load directly; skip redundant fileExists syscall) ──
        if let img = NSImage(contentsOf: diskURL) { return img }

        // ── 2. Branch: SVG uses the C++ lunasvg bridge; everything else uses ImageIO ─────
        if url.pathExtension.lowercased() == "svg" {
            return generateSvgThumbnail(source: url, cacheURL: diskURL)
        }

        // ── 3. Raster images: ImageIO (thread-safe, decodes only thumbnail data) ─────────
        guard let source = CGImageSourceCreateWithURL(url as CFURL, nil) else { return nil }
        guard let cgThumb = CGImageSourceCreateThumbnailAtIndex(
            source, 0, ThumbnailService.thumbnailOptions as CFDictionary
        ) else { return nil }

        // ── 4. Persist PNG to disk cache ─────────────────────────────────────────────────
        if let dest = CGImageDestinationCreateWithURL(
            diskURL as CFURL, UTType.png.identifier as CFString, 1, nil)
        {
            CGImageDestinationAddImage(dest, cgThumb, nil)
            CGImageDestinationFinalize(dest)
        }

        return NSImage(cgImage: cgThumb, size: .zero)
    }

    /// Generate a PNG thumbnail for an SVG file via the C++ lunasvg bridge.
    /// The C++ function writes the PNG directly to `cacheURL`.
    private func generateSvgThumbnail(source url: URL, cacheURL: URL) -> NSImage? {
        let result = kepler.KPSvgConverter.RenderSvgToPng(
            std.string(url.path),
            std.string(cacheURL.path)
        )
        guard result == 0 else { return nil }
        return NSImage(contentsOf: cacheURL)
    }
}
