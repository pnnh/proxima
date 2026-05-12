import Foundation
import MTGravity

enum WorkerError: LocalizedError {
    case remote(String)
    var errorDescription: String? {
        if case .remote(let msg) = self { return msg }
        return nil
    }
}

// Bridges the C callback's void* context to a Swift continuation.
private final class ContinuationBox: @unchecked Sendable {
    let continuation: CheckedContinuation<String, Error>
    init(_ c: CheckedContinuation<String, Error>) { continuation = c }
}

private final class LoadContinuationBox: @unchecked Sendable {
    let continuation: CheckedContinuation<Void, Error>
    init(_ c: CheckedContinuation<Void, Error>) { continuation = c }
}

@MainActor
final class WorkerService: ObservableObject {
    static let shared = WorkerService()

    @Published private(set) var isRunning = false

    func start() {
        let ptr = Unmanaged.passUnretained(self).toOpaque()
        WorkerManagerSetCrashCallback({ ctx in
            // Always called on the main queue (dispatched by WorkerManagerStart).
            guard let ctx else { return }
            let svc = Unmanaged<WorkerService>.fromOpaque(ctx).takeUnretainedValue()
            svc.isRunning = false
        }, ptr)
        WorkerManagerStart()
        isRunning = true
    }

    func stop() {
        WorkerManagerStop()
        isRunning = false
    }

    /// Asks the worker process to load a model by its full absolute path.
    /// Sending the full path avoids sandbox HOME-resolution differences between
    /// the UI process and the KeplerWorker XPC service.
    func loadModel(_ url: URL) async throws {
        let filename = url.path
        try await withCheckedThrowingContinuation { (cont: CheckedContinuation<Void, Error>) in
            let box = LoadContinuationBox(cont)
            let ptr = Unmanaged.passRetained(box).toOpaque()
            WorkerManagerLoadModel(filename, { error, ctx in
                let b = Unmanaged<LoadContinuationBox>.fromOpaque(ctx!).takeRetainedValue()
                if let e = error {
                    b.continuation.resume(throwing: WorkerError.remote(String(cString: e)))
                } else {
                    b.continuation.resume()
                }
            }, ptr)
        }
    }

    func generate(_ prompt: String) async throws -> String {
        try await withCheckedThrowingContinuation { (cont: CheckedContinuation<String, Error>) in
            let box = ContinuationBox(cont)
            let ptr = Unmanaged.passRetained(box).toOpaque()
            WorkerManagerGenerate(prompt, { result, error, ctx in
                let b = Unmanaged<ContinuationBox>.fromOpaque(ctx!).takeRetainedValue()
                if let e = error {
                    b.continuation.resume(throwing: WorkerError.remote(String(cString: e)))
                } else if let r = result {
                    b.continuation.resume(returning: String(cString: r))
                } else {
                    b.continuation.resume(throwing: WorkerError.remote("nil result"))
                }
            }, ptr)
        }
    }
}
