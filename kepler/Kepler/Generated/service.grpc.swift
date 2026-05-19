// Generated from magnetic/protocol/service.proto
// Regenerate with: make proto-gen (see kepler/Makefile)
// swiftlint:disable all

import GRPCCore
import GRPCProtobuf

// MARK: - MagneticService client protocol

public protocol MagneticServiceClient: Sendable {
    func chat(
        request: Magnetic_ChatRequest,
        handler: @Sendable @escaping (Magnetic_ChatChunk) async throws -> Void
    ) async throws

    func generate(
        request: Magnetic_GenerateRequest,
        handler: @Sendable @escaping (Magnetic_GenerateChunk) async throws -> Void
    ) async throws

    func loadModel(request: Magnetic_LoadModelRequest) async throws -> Magnetic_LoadModelResponse
    func unloadModel(request: Magnetic_UnloadModelRequest) async throws -> Magnetic_UnloadModelResponse
    func analyzeImage(request: Magnetic_AnalyzeImageRequest) async throws -> Magnetic_AnalyzeImageResponse
    func getStatus(request: Magnetic_StatusRequest) async throws -> Magnetic_StatusResponse
    func listModels(request: Magnetic_ListModelsRequest) async throws -> Magnetic_ListModelsResponse
}

// MARK: - Service descriptor

public enum MagneticService {
    public static let descriptor = ServiceDescriptor(fullyQualifiedService: "magnetic.MagneticService")

    public static let methods: [MethodDescriptor] = [
        MethodDescriptor(service: descriptor, method: "Chat", type: .serverStreaming),
        MethodDescriptor(service: descriptor, method: "Generate", type: .serverStreaming),
        MethodDescriptor(service: descriptor, method: "LoadModel", type: .unary),
        MethodDescriptor(service: descriptor, method: "UnloadModel", type: .unary),
        MethodDescriptor(service: descriptor, method: "AnalyzeImage", type: .unary),
        MethodDescriptor(service: descriptor, method: "GetStatus", type: .unary),
        MethodDescriptor(service: descriptor, method: "ListModels", type: .unary),
    ]
}
