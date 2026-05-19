// Generated from magnetic/protocol/service.proto
// Regenerate with: make proto-gen (see kepler/Makefile)
// swiftlint:disable all

import Foundation
import SwiftProtobuf

// MARK: - Request/Response types

public struct Magnetic_ChatRequest: Sendable {
    public var prompt: String = ""
    public var maxTokens: Int32 = 0
    public var temperature: Float = 0
    public init() {}
}

public struct Magnetic_ChatChunk: Sendable {
    public var token: String = ""
    public var isFinal: Bool = false
    public init() {}
}

public struct Magnetic_GenerateRequest: Sendable {
    public var prompt: String = ""
    public var maxTokens: Int32 = 0
    public var modelName: String = ""
    public init() {}
}

public struct Magnetic_GenerateChunk: Sendable {
    public var token: String = ""
    public var isFinal: Bool = false
    public init() {}
}

public struct Magnetic_LoadModelRequest: Sendable {
    public var modelPath: String = ""
    public init() {}
}

public struct Magnetic_LoadModelResponse: Sendable {
    public var success: Bool = false
    public var message: String = ""
    public init() {}
}

public struct Magnetic_UnloadModelRequest: Sendable {
    public init() {}
}

public struct Magnetic_UnloadModelResponse: Sendable {
    public var success: Bool = false
    public init() {}
}

public struct Magnetic_AnalyzeImageRequest: Sendable {
    public var imagePath: String = ""
    public var prompt: String = ""
    public init() {}
}

public struct Magnetic_AnalyzeImageResponse: Sendable {
    public var result: String = ""
    public init() {}
}

public struct Magnetic_StatusRequest: Sendable {
    public init() {}
}

public struct Magnetic_StatusResponse: Sendable {
    public var ready: Bool = false
    public var modelName: String = ""
    public var version: String = ""
    public init() {}
}

public struct Magnetic_ListModelsRequest: Sendable {
    public init() {}
}

public struct Magnetic_ModelInfo: Sendable {
    public var name: String = ""
    public var path: String = ""
    public var sizeBytes: Int64 = 0
    public init() {}
}

public struct Magnetic_ListModelsResponse: Sendable {
    public var models: [Magnetic_ModelInfo] = []
    public init() {}
}
