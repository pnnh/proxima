import Foundation
import MTKepler

enum WorkerError: Error {
    case remote(String)
}

// Bridges the C callback's void* context to a Swift continuation.
private final class ContinuationBox: @unchecked Sendable {
    let continuation: CheckedContinuation<String, Error>
    init(_ c: CheckedContinuation<String, Error>) { continuation = c }
}

@MainActor
final class WorkerService: ObservableObject {
    static let shared = WorkerService()

    @Published private(set) var isRunning = false

    func start() {
        let ptr = Unmanaged.passUnretained(self).toOpaque()
        WorkerManagerSetCrashCallback({ ctx in
            guard let ctx else { return }
            let svc = Unmanaged<WorkerService>.fromOpaque(ctx).takeUnretainedValue()
            Task { @MainActor in svc.isRunning = false }
        }, ptr)
        WorkerManagerStart()
        isRunning = true
    }

    func stop() {
        WorkerManagerStop()
        isRunning = false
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
