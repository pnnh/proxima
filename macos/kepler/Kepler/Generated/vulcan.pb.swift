// Generated from vulcan/protocol/vulcan.proto
// Hand-written to mirror protoc-gen-swift output (protoc-gen-swift/protoc-gen-grpc-swift
// are not installed on this machine — see specs/007-vulcan-index-search/research.md §1).
// swiftlint:disable all

import Foundation
import SwiftProtobuf

// MARK: - ErrorCode

public enum Vulcan_ErrorCode: Int, Sendable {
    case ok               = 0
    case invalidArgument  = 1
    case locationReadonly = 2
    case indexInProgress  = 3
    case indexNotReady    = 4
    case internalError    = 5

    public init(rawProtoValue: Int) {
        self = Vulcan_ErrorCode(rawValue: rawProtoValue) ?? .internalError
    }
}

// MARK: - Request/Response types

public struct Vulcan_IndexRequest: Sendable {
    public var locationPath: String = ""
    public init() {}
}

public struct Vulcan_IndexResponse: Sendable {
    public var success: Bool = false
    public var errorCode: Vulcan_ErrorCode = .ok
    public var message: String = ""
    public var indexedFileCount: Int32 = 0
    public init() {}
}

public struct Vulcan_SearchRequest: Sendable {
    public var locationPath: String = ""
    public var subDir: String = ""
    public var keyword: String = ""
    public var sortBy: String = ""
    public var ascending: Bool = true
    public init() {}
}

public struct Vulcan_SearchResultItem: Sendable {
    public var name: String = ""
    public var relativePath: String = ""
    public var isDirectory: Bool = false
    public var size: Int64 = 0
    public var modifiedTime: Int64 = 0
    public var kind: String = ""
    public init() {}
}

public struct Vulcan_SearchResponse: Sendable {
    public var success: Bool = false
    public var errorCode: Vulcan_ErrorCode = .ok
    public var message: String = ""
    public var items: [Vulcan_SearchResultItem] = []
    public var hasMore: Bool = false
    public var indexInProgress: Bool = false
    public init() {}
}
