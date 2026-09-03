import Combine
import Foundation
import GRPCCore
import GRPCNIOTransportHTTP2
import GRPCProtobuf
import SwiftProtobuf
import Logging

private typealias VulcanTransport = HTTP2ClientTransport.Posix

// MARK: - VulcanGRPCClient

@MainActor
public final class VulcanGRPCClient: ObservableObject {
    public static let shared = VulcanGRPCClient()

    @Published public var connectionState: ConnectionState = .disconnected

    private var grpcClient: GRPCClient<VulcanTransport>?
    private var serviceClient: VulcanServiceClientImpl?
    private var runTask: Task<Void, Never>?

    private var logger = Logger(label: "VulcanGRPCClient")

    private init() {}

    // MARK: - Connect / Disconnect

    public func connect(host: String = "127.0.0.1", port: Int = 50052) async {
        guard connectionState == .disconnected else { return }
        connectionState = .connecting

        do {
            let transport = try VulcanTransport(
                target: .dns(host: host, port: port),
                transportSecurity: .plaintext,
                config: .defaults
            )
            let client = GRPCClient(transport: transport)
            self.grpcClient = client
            self.serviceClient = VulcanServiceClientImpl(wrapping: client)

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

    // MARK: - UpdateIndex (unary)

    public func updateIndex(locationPath: String) async throws -> Vulcan_IndexResponse {
        guard let client = serviceClient else { throw VulcanError.notConnected }
        var request = Vulcan_IndexRequest()
        request.locationPath = locationPath
        return try await client.updateIndex(request: request)
    }

    // MARK: - Search (unary)

    public func search(
        locationPath: String,
        subDir: String,
        keyword: String,
        sortBy: String = "name",
        ascending: Bool = true
    ) async throws -> Vulcan_SearchResponse {
        guard let client = serviceClient else { throw VulcanError.notConnected }
        var request = Vulcan_SearchRequest()
        request.locationPath = locationPath
        request.subDir = subDir
        request.keyword = keyword
        request.sortBy = sortBy
        request.ascending = ascending
        return try await client.search(request: request)
    }
}

// MARK: - Internal service client wrapper

private final class VulcanServiceClientImpl: VulcanServiceClient, Sendable {
    private let wrapped: GRPCClient<VulcanTransport>

    init(wrapping client: GRPCClient<VulcanTransport>) {
        self.wrapped = client
    }

    func updateIndex(request: Vulcan_IndexRequest) async throws -> Vulcan_IndexResponse {
        try await wrapped.unary(
            request: ClientRequest(message: request, metadata: [:]),
            descriptor: VulcanService.methods[2],
            serializer: ProtobufSerializer<Vulcan_IndexRequest>(),
            deserializer: ProtobufDeserializer<Vulcan_IndexResponse>(),
            options: .defaults
        ) { response in
            try response.message
        }
    }

    func search(request: Vulcan_SearchRequest) async throws -> Vulcan_SearchResponse {
        try await wrapped.unary(
            request: ClientRequest(message: request, metadata: [:]),
            descriptor: VulcanService.methods[3],
            serializer: ProtobufSerializer<Vulcan_SearchRequest>(),
            deserializer: ProtobufDeserializer<Vulcan_SearchResponse>(),
            options: .defaults
        ) { response in
            try response.message
        }
    }
}

// MARK: - Errors

public enum VulcanError: LocalizedError {
    case notConnected
    case rpcFailed(String)

    public var errorDescription: String? {
        switch self {
        case .notConnected:
            return "Not connected to vulcan server. Please connect first."
        case .rpcFailed(let message):
            return "RPC failed: \(message)"
        }
    }
}

// MARK: - SwiftProtobuf bridge

private protocol VulcanProtoMessage: SwiftProtobuf.Message {}

extension VulcanProtoMessage {
    public static var _protobuf_nameMap: SwiftProtobuf._NameMap { .init() }

    public func isEqualTo(message: any SwiftProtobuf.Message) -> Bool {
        guard let other = message as? Self else { return false }
        return (try? self.serializedData()) == (try? other.serializedData())
    }
}

extension Vulcan_IndexRequest: VulcanProtoMessage {
    public static let protoMessageName = "vulcan.IndexRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.locationPath)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.locationPath.isEmpty {
            try visitor.visitSingularStringField(value: self.locationPath, fieldNumber: 1)
        }
    }
}

extension Vulcan_IndexResponse: VulcanProtoMessage {
    public static let protoMessageName = "vulcan.IndexResponse"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularBoolField(value: &self.success)
            case 2:
                var raw: Int32 = 0
                try decoder.decodeSingularInt32Field(value: &raw)
                self.errorCode = Vulcan_ErrorCode(rawProtoValue: Int(raw))
            case 3: try decoder.decodeSingularStringField(value: &self.message)
            case 4: try decoder.decodeSingularInt32Field(value: &self.indexedFileCount)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if self.success {
            try visitor.visitSingularBoolField(value: self.success, fieldNumber: 1)
        }
        if self.errorCode != .ok {
            try visitor.visitSingularInt32Field(value: Int32(self.errorCode.rawValue), fieldNumber: 2)
        }
        if !self.message.isEmpty {
            try visitor.visitSingularStringField(value: self.message, fieldNumber: 3)
        }
        if self.indexedFileCount != 0 {
            try visitor.visitSingularInt32Field(value: self.indexedFileCount, fieldNumber: 4)
        }
    }
}

extension Vulcan_SearchRequest: VulcanProtoMessage {
    public static let protoMessageName = "vulcan.SearchRequest"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.locationPath)
            case 2: try decoder.decodeSingularStringField(value: &self.subDir)
            case 3: try decoder.decodeSingularStringField(value: &self.keyword)
            case 4: try decoder.decodeSingularStringField(value: &self.sortBy)
            case 5: try decoder.decodeSingularBoolField(value: &self.ascending)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.locationPath.isEmpty {
            try visitor.visitSingularStringField(value: self.locationPath, fieldNumber: 1)
        }
        if !self.subDir.isEmpty {
            try visitor.visitSingularStringField(value: self.subDir, fieldNumber: 2)
        }
        if !self.keyword.isEmpty {
            try visitor.visitSingularStringField(value: self.keyword, fieldNumber: 3)
        }
        if !self.sortBy.isEmpty {
            try visitor.visitSingularStringField(value: self.sortBy, fieldNumber: 4)
        }
        if self.ascending {
            try visitor.visitSingularBoolField(value: self.ascending, fieldNumber: 5)
        }
    }
}

extension Vulcan_SearchResultItem: VulcanProtoMessage {
    public static let protoMessageName = "vulcan.SearchResultItem"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularStringField(value: &self.name)
            case 2: try decoder.decodeSingularStringField(value: &self.relativePath)
            case 3: try decoder.decodeSingularBoolField(value: &self.isDirectory)
            case 4: try decoder.decodeSingularInt64Field(value: &self.size)
            case 5: try decoder.decodeSingularInt64Field(value: &self.modifiedTime)
            case 6: try decoder.decodeSingularStringField(value: &self.kind)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if !self.name.isEmpty {
            try visitor.visitSingularStringField(value: self.name, fieldNumber: 1)
        }
        if !self.relativePath.isEmpty {
            try visitor.visitSingularStringField(value: self.relativePath, fieldNumber: 2)
        }
        if self.isDirectory {
            try visitor.visitSingularBoolField(value: self.isDirectory, fieldNumber: 3)
        }
        if self.size != 0 {
            try visitor.visitSingularInt64Field(value: self.size, fieldNumber: 4)
        }
        if self.modifiedTime != 0 {
            try visitor.visitSingularInt64Field(value: self.modifiedTime, fieldNumber: 5)
        }
        if !self.kind.isEmpty {
            try visitor.visitSingularStringField(value: self.kind, fieldNumber: 6)
        }
    }
}

extension Vulcan_SearchResponse: VulcanProtoMessage {
    public static let protoMessageName = "vulcan.SearchResponse"

    public var unknownFields: SwiftProtobuf.UnknownStorage {
        get { .init() }
        set {}
    }

    public mutating func decodeMessage<D: SwiftProtobuf.Decoder>(decoder: inout D) throws {
        while let fieldNumber = try decoder.nextFieldNumber() {
            switch fieldNumber {
            case 1: try decoder.decodeSingularBoolField(value: &self.success)
            case 2:
                var raw: Int32 = 0
                try decoder.decodeSingularInt32Field(value: &raw)
                self.errorCode = Vulcan_ErrorCode(rawProtoValue: Int(raw))
            case 3: try decoder.decodeSingularStringField(value: &self.message)
            case 4: try decoder.decodeRepeatedMessageField(value: &self.items)
            case 5: try decoder.decodeSingularBoolField(value: &self.hasMore)
            case 6: try decoder.decodeSingularBoolField(value: &self.indexInProgress)
            default: break
            }
        }
    }

    public func traverse<V: SwiftProtobuf.Visitor>(visitor: inout V) throws {
        if self.success {
            try visitor.visitSingularBoolField(value: self.success, fieldNumber: 1)
        }
        if self.errorCode != .ok {
            try visitor.visitSingularInt32Field(value: Int32(self.errorCode.rawValue), fieldNumber: 2)
        }
        if !self.message.isEmpty {
            try visitor.visitSingularStringField(value: self.message, fieldNumber: 3)
        }
        if !self.items.isEmpty {
            try visitor.visitRepeatedMessageField(value: self.items, fieldNumber: 4)
        }
        if self.hasMore {
            try visitor.visitSingularBoolField(value: self.hasMore, fieldNumber: 5)
        }
        if self.indexInProgress {
            try visitor.visitSingularBoolField(value: self.indexInProgress, fieldNumber: 6)
        }
    }
}
