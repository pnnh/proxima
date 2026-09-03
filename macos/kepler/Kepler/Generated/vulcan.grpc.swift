// Generated from vulcan/protocol/vulcan.proto
// Hand-written to mirror protoc-gen-grpc-swift output (see vulcan.pb.swift header comment).
// swiftlint:disable all

import GRPCCore
import GRPCProtobuf

// MARK: - VulcanService client protocol

public protocol VulcanServiceClient: Sendable {
    func updateIndex(request: Vulcan_IndexRequest) async throws -> Vulcan_IndexResponse
    func search(request: Vulcan_SearchRequest) async throws -> Vulcan_SearchResponse
}

// MARK: - Service descriptor

public enum VulcanService {
    public static let descriptor = ServiceDescriptor(fullyQualifiedService: "vulcan.VulcanService")

    // Order matches the RPC declaration order in vulcan.proto — method
    // indices below must line up with it even though ConvertWebP/ConvertSvg
    // are not exposed through VulcanServiceClient (Kepler does not call them).
    public static let methods: [MethodDescriptor] = [
        MethodDescriptor(service: descriptor, method: "ConvertWebP", type: .unary),
        MethodDescriptor(service: descriptor, method: "ConvertSvg", type: .unary),
        MethodDescriptor(service: descriptor, method: "UpdateIndex", type: .unary),
        MethodDescriptor(service: descriptor, method: "Search", type: .unary),
    ]
}
