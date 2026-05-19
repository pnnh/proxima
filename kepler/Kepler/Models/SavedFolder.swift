import Foundation
import SwiftData

/// Persists a user-chosen directory across app launches.
/// The `bookmarkData` holds a security-scoped bookmark so the sandbox allows
/// re-access after a restart, even if the user has moved the app binary.
@Model
final class SavedFolder {
    var displayName: String
    /// Last-known path string — for display only; may be stale after a rename.
    var path: String
    /// Security-scoped bookmark data created with `.withSecurityScope`.
    var bookmarkData: Data
    var addedAt: Date

    init(displayName: String, path: String, bookmarkData: Data) {
        self.displayName = displayName
        self.path        = path
        self.bookmarkData = bookmarkData
        self.addedAt     = Date()
    }
}
