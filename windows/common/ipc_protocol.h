#pragma once

// ---------------------------------------------------------------------------
// Shared IPC message definitions for the WorkerManager ↔ WorkerProcess pipe.
// Both the CppWinRTComponent (UI side) and WorkerProcess (worker side) include
// this header.
//
// Wire format (little-endian):
//   [4-byte uint32 : payload length N] [N bytes : MessagePack payload]
//
// Request payload (map):
//   { "id"   : uint64,
//     "type" : str,
//     "data" : bin (optional) }
//
// Response payload (map):
//   { "id"      : uint64,
//     "ok"      : bool,
//     "data"    : bin (optional),
//     "error"   : str (present when ok==false) }
// ---------------------------------------------------------------------------

namespace ProximaIpc
{
    // Well-known request type strings.
    inline constexpr const char* kTypeAnalyzeImage = "analyze_image";
    inline constexpr const char* kTypeAnalyzeText  = "analyze_text";
    inline constexpr const char* kTypeGenerate      = "generate";
    inline constexpr const char* kTypeCancel        = "cancel";
    inline constexpr const char* kTypePing          = "ping";

    // Maximum accepted message size (16 MiB) to guard against runaway allocations.
    inline constexpr uint32_t kMaxMessageBytes = 16u * 1024u * 1024u;
}
