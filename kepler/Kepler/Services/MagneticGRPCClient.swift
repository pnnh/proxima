import Combine
import Foundation
import GRPCCore
import GRPCNIOTransportHTTP2
import GRPCProtobuf
import SwiftProtobuf
import Logging

private typealias MagneticTransport = HTTP2ClientTransport.Posix

// MARK: - Connection state

public enum ConnectionState: Equatable {
    case disconnected
    case connecting
    case connected
    case error(String)

    public static func == (lhs: ConnectionState, rhs: ConnectionState) -> Bool {
        switch (lhs, rhs) {
        case (.disconnected, .disconnected), (.connecting, .connecting), (.connected, .connected):
            return true
        case let (.error(a), .error(b)):
            return a == b
        default:
            return false
        }
    }
}

// MARK: - MagneticGRPCClient

@MainActor
public final class MagneticGRPCClient: ObservableObject {
    public static let shared = MagneticGRPCClient()

    @Published public var connectionState: ConnectionState = .disconnected

    private var grpcClient: GRPCClient<MagneticTransport>?
    private var serviceClient: MagneticServiceClientImpl?
    private var runTask: Task<Void, Never>?
    
    private var logger = Logger(label: "MagneticGRPCClient")

    private init() {}

    // MARK: - Connect / Disconnect

    public func connect(host: String = "127.0.0.1", port: Int = 50051, authToken: String = "") async {
        guard connectionState == .disconnected else { return }
        connectionState = .connecting

        do {
            let transport = try MagneticTransport(
                target: .dns(host: host, port: port),
                transportSecurity: .plaintext,
                config: .defaults
            )
            let client = GRPCClient(transport: transport)
            self.grpcClient = client
            self.serviceClient = MagneticServiceClientImpl(wrapping: client, authToken: authToken)

            runTask = Task { [client] in
                do {
                    try await client.runConnections()
                } catch is CancellationError {
                    logger.error("Connection unexpectedly closed")
                } catch {
                    await MainActor.run {
                        self.connectionState = .error(error.localizedDescription)
                        logger.error("Connection error: \(error.localizedDescription)")
                    }
                }
            }
            connectionState = .connected
        } catch {
            grpcClient = nil
            serviceClient = nil
            logger.error("Failed to connect: \(error.localizedDescription)")
            connectionState = .error(error.localizedDescription)
        }
    }

    public func disconnect() {
        grpcClient?.beginGracefulShutdown()
        runTask?.cancel()
        runTask = nil
        grpcClient = nil
        serviceClient = nil
        connectionState = .disconnected
    }

    // MARK: - Generate (streaming)

    public func generate(prompt: String, maxTokens: Int = 512, modelName: String = "") -> AsyncThrowingStream<String, Error> {
        AsyncThrowingStream { continuation in
            guard let client = serviceClient else {
                continuation.finish(throwing: MagneticError.notConnected)
                return
            }

            let task = Task {
                do {
                    var request = Magnetic_GenerateRequest()
                    request.prompt = prompt
                    request.maxTokens = Int32(maxTokens)
                    request.modelName = modelName

                    try await client.generate(request: request) { chunk in
                        if !chunk.isFinal {
                            continuation.yield(chunk.token)
                        }
                    }
                    continuation.finish()
                } catch {
                    continuation.finish(throwing: MagneticError.rpcFailed(error.localizedDescription))
                }
            }

            continuation.onTermination = { _ in
                task.cancel()
            }
        }
    }

    // MARK: - Chat (streaming)

    public func chat(prompt: String, maxTokens: Int = 512) -> AsyncThrowingStream<String, Error> {
        AsyncThrowingStream { continuation in
            guard let client = serviceClient else {
                continuation.finish(throwing: MagneticError.notConnected)
                return
            }

            let task = Task {
                do {
                    var request = Magnetic_ChatRequest()
                    request.prompt = prompt
                    request.maxTokens = Int32(maxTokens)

                    try await client.chat(request: request) { chunk in
                        if !chunk.isFinal {
                            continuation.yield(chunk.token)
                        }
                    }
                    continuation.finish()
                } catch {
                    continuation.finish(throwing: MagneticError.rpcFailed(error.localizedDescription))
                }
            }

            continuation.onTermination = { _ in
                task.cancel()
            }
        }
    }

    // MARK: - AnalyzeImage (unary)

    public func analyzeImage(path: String, prompt: String = "Describe this image.") async throws -> String {
        guard let client = serviceClient else { throw MagneticError.notConnected }

        var request = Magnetic_AnalyzeImageRequest()
        request.imagePath = path
        request.prompt = prompt

        let response = try await client.analyzeImage(request: request)
        return response.result
    }

    // MARK: - GetStatus (health check)

    public func getStatus() async throws -> Bool {
        guard let client = serviceClient else { throw MagneticError.notConnected }
        let response = try await client.getStatus(request: Magnetic_StatusRequest())
        return response.ready
    }

    // MARK: - ListModels (unary)

    public func listModels() async throws -> [Magnetic_ModelInfo] {
        guard let client = serviceClient else {
            throw MagneticError.notConnected
        }
        let response = try await client.listModels(request: Magnetic_ListModelsRequest())
        return response.models
    }
}

// MARK: - Internal service client wrapper

private final class MagneticServiceClientImpl: MagneticServiceClient, Sendable {
    private let wrapped: GRPCClient<MagneticTransport>
    private let authToken: String

    init(wrapping client: GRPCClient<MagneticTransport>, authToken: String) {
        self.wrapped = client
        self.authToken = authToken
    }

    private var requestMetadata: Metadata {
        guard !authToken.isEmpty else { return [:] }

        var metadata = Metadata()
        metadata.addString(authToken, forKey: "x-auth-token")
        return metadata
    }

    func chat(
        request: Magnetic_ChatRequest,
        handler: @Sendable @escaping (Magnetic_ChatChunk) async throws -> Void
    ) async throws {
        try await wrapped.serverStreaming(
            request: ClientRequest(message: request, metadata: requestMetadata),
            descriptor: MagneticService.methods[0],
            serializer: ProtobufSerializer<Magnetic_ChatRequest>(),
            deserializer: ProtobufDeserializer<Magnetic_ChatChunk>(),
            options: .defaults
        ) { response in
            for try await chunk in response.messages {
                try await handler(chunk)
            }
        }
    }

    func generate(
        request: Magnetic_GenerateRequest,
        handler: @Sendable @escaping (Magnetic_GenerateChunk) async throws -> Void
    ) async throws {
        try await wrapped.serverStreaming(
            request: ClientRequest(message: request, metadata: requestMetadata),
            descriptor: MagneticService.methods[1],
            serializer: ProtobufSerializer<Magnetic_GenerateRequest>(),
            deserializer: ProtobufDeserializer<Magnetic_GenerateChunk>(),
            options: .defaults
        ) { response in
            for try await chunk in response.messages {
                try await handler(chunk)
            }
        }
    }

    func loadModel(request: Magnetic_LoadModelRequest) async throws -> Magnetic_LoadModelResponse {
        try await wrapped.unary(
            request: ClientRequest(message: request, metadata: requestMetadata),
            descriptor: MagneticService.methods[2],
            serializer: ProtobufSerializer<Magnetic_LoadModelRequest>(),
            deserializer: ProtobufDeserializer<Magnetic_LoadModelResponse>(),
            options: .defaults
        ) { response in
            try response.message
        }
    }

    func unloadModel(request: Magnetic_UnloadModelRequest) async throws -> Magnetic_UnloadModelResponse {
        try await wrapped.unary(
            request: ClientRequest(message: request, metadata: requestMetadata),
            descriptor: MagneticService.methods[3],
            serializer: ProtobufSerializer<Magnetic_UnloadModelRequest>(),
            deserializer: ProtobufDeserializer<Magnetic_UnloadModelResponse>(),
            options: .defaults
        ) { response in
            try response.message
        }
    }

    func analyzeImage(request: Magnetic_AnalyzeImageRequest) async throws -> Magnetic_AnalyzeImageResponse {
        try await wrapped.unary(
            request: ClientRequest(message: request, metadata: requestMetadata),
            descriptor: MagneticService.methods[4],
            serializer: ProtobufSerializer<Magnetic_AnalyzeImageRequest>(),
            deserializer: ProtobufDeserializer<Magnetic_AnalyzeImageResponse>(),
            options: .defaults
        ) { response in
            try response.message
        }
    }

    func getStatus(request: Magnetic_StatusRequest) async throws -> Magnetic_StatusResponse {
        try await wrapped.unary(
            request: ClientRequest(message: request, metadata: requestMetadata),
            descriptor: MagneticService.methods[5],
            serializer: ProtobufSerializer<Magnetic_StatusRequest>(),
            deserializer: ProtobufDeserializer<Magnetic_StatusResponse>(),
            options: .defaults
        ) { response in
            try response.message
        }
    }

    func listModels(request: Magnetic_ListModelsRequest) async throws -> Magnetic_ListModelsResponse {
        try await wrapped.unary(
            request: ClientRequest(message: request, metadata: requestMetadata),
            descriptor: MagneticService.methods[6],
            serializer: ProtobufSerializer<Magnetic_ListModelsRequest>(),
            deserializer: ProtobufDeserializer<Magnetic_ListModelsResponse>(),
            options: .defaults
        ) { response in
            try response.message
        }
    }
}

// MARK: - Errors

public enum MagneticError: LocalizedError {
    case notConnected
    case rpcFailed(String)

    public var errorDescription: String? {
        switch self {
        case .notConnected:
            return "Not connected to magnetic server. Please connect first."
        case .rpcFailed(let message):
            return "RPC failed: \(message)"
        }
    }
}

// MARK: - SwiftProtobuf bridge

private protocol MagneticProtoMessage: SwiftProtobuf.Message {}

extension MagneticProtoMessage {
    public static var _protobuf_nameMap: SwiftProtobuf._NameMap { .init() }

    public func isEqualTo(message: any SwiftProtobuf.Message) -> Bool {
        guard let other = message as? Self else { return false }
        return (try? self.serializedData()) == (try? other.serializedData())
    }
}

extension Magnetic_ChatRequest: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.ChatRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.prompt)
            case 2: try decoder.decodeSingularInt32Field(value: &self.maxTokens)
            case 3: try decoder.decodeSingularFloatField(value: &self.temperature)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.prompt.isEmpty {
            try visitor.visitSingularStringField(value: self.prompt, fieldNumber: 1)
        }
        if self.maxTokens != 0 {
            try visitor.visitSingularInt32Field(value: self.maxTokens, fieldNumber: 2)
        }
        if self.temperature != 0 {
            try visitor.visitSingularFloatField(value: self.temperature, fieldNumber: 3)
        }
    }
}

extension Magnetic_ChatChunk: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.ChatChunk"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.token)
            case 2: try decoder.decodeSingularBoolField(value: &self.isFinal)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.token.isEmpty {
            try visitor.visitSingularStringField(value: self.token, fieldNumber: 1)
        }
        if self.isFinal {
            try visitor.visitSingularBoolField(value: self.isFinal, fieldNumber: 2)
        }
    }
}

extension Magnetic_GenerateRequest: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.GenerateRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.prompt)
            case 2: try decoder.decodeSingularInt32Field(value: &self.maxTokens)
            case 3: try decoder.decodeSingularStringField(value: &self.modelName)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.prompt.isEmpty {
            try visitor.visitSingularStringField(value: self.prompt, fieldNumber: 1)
        }
        if self.maxTokens != 0 {
            try visitor.visitSingularInt32Field(value: self.maxTokens, fieldNumber: 2)
        }
        if !self.modelName.isEmpty {
            try visitor.visitSingularStringField(value: self.modelName, fieldNumber: 3)
        }
    }
}

extension Magnetic_GenerateChunk: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.GenerateChunk"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.token)
            case 2: try decoder.decodeSingularBoolField(value: &self.isFinal)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.token.isEmpty {
            try visitor.visitSingularStringField(value: self.token, fieldNumber: 1)
        }
        if self.isFinal {
            try visitor.visitSingularBoolField(value: self.isFinal, fieldNumber: 2)
        }
    }
}

extension Magnetic_LoadModelRequest: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.LoadModelRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.modelPath)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.modelPath.isEmpty {
            try visitor.visitSingularStringField(value: self.modelPath, fieldNumber: 1)
        }
    }
}

extension Magnetic_LoadModelResponse: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.LoadModelResponse"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularBoolField(value: &self.success)
            case 2: try decoder.decodeSingularStringField(value: &self.message)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if self.success {
            try visitor.visitSingularBoolField(value: self.success, fieldNumber: 1)
        }
        if !self.message.isEmpty {
            try visitor.visitSingularStringField(value: self.message, fieldNumber: 2)
        }
    }
}

extension Magnetic_UnloadModelRequest: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.UnloadModelRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {}
}

extension Magnetic_UnloadModelResponse: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.UnloadModelResponse"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularBoolField(value: &self.success)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if self.success {
            try visitor.visitSingularBoolField(value: self.success, fieldNumber: 1)
        }
    }
}

extension Magnetic_AnalyzeImageRequest: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.AnalyzeImageRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.imagePath)
            case 2: try decoder.decodeSingularStringField(value: &self.prompt)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.imagePath.isEmpty {
            try visitor.visitSingularStringField(value: self.imagePath, fieldNumber: 1)
        }
        if !self.prompt.isEmpty {
            try visitor.visitSingularStringField(value: self.prompt, fieldNumber: 2)
        }
    }
}

extension Magnetic_AnalyzeImageResponse: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.AnalyzeImageResponse"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.result)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.result.isEmpty {
            try visitor.visitSingularStringField(value: self.result, fieldNumber: 1)
        }
    }
}

extension Magnetic_StatusRequest: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.StatusRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {}
}

extension Magnetic_StatusResponse: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.StatusResponse"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularBoolField(value: &self.ready)
            case 2: try decoder.decodeSingularStringField(value: &self.modelName)
            case 3: try decoder.decodeSingularStringField(value: &self.version)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if self.ready {
            try visitor.visitSingularBoolField(value: self.ready, fieldNumber: 1)
        }
        if !self.modelName.isEmpty {
            try visitor.visitSingularStringField(value: self.modelName, fieldNumber: 2)
        }
        if !self.version.isEmpty {
            try visitor.visitSingularStringField(value: self.version, fieldNumber: 3)
        }
    }
}

extension Magnetic_ListModelsRequest: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.ListModelsRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {}
}

extension Magnetic_ModelInfo: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.ModelInfo"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.name)
            case 2: try decoder.decodeSingularStringField(value: &self.path)
            case 3: try decoder.decodeSingularInt64Field(value: &self.sizeBytes)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.name.isEmpty {
            try visitor.visitSingularStringField(value: self.name, fieldNumber: 1)
        }
        if !self.path.isEmpty {
            try visitor.visitSingularStringField(value: self.path, fieldNumber: 2)
        }
        if self.sizeBytes != 0 {
            try visitor.visitSingularInt64Field(value: self.sizeBytes, fieldNumber: 3)
        }
    }
}

extension Magnetic_ListModelsResponse: MagneticProtoMessage {
    public static let protoMessageName = "magnetic.ListModelsResponse"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeRepeatedMessageField(value: &self.models)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.models.isEmpty {
            try visitor.visitRepeatedMessageField(value: self.models, fieldNumber: 1)
        }
    }
}
