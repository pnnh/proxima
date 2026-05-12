#pragma once

// Cross-platform IPC message type constants.
// Transport is platform-specific (Named Pipe on Windows, XPC on macOS).
//
// Wire format (MessagePack map):
//   Request:  { "id": uint64, "type": str, "data": bin }
//   Response: { "id": uint64, "ok": bool, "data": bin, "error": str }

namespace ProximaIpc
{
    inline constexpr const char* kTypeGenerate    = "generate";
    inline constexpr const char* kTypeLoadModel   = "load_model";
    inline constexpr const char* kTypeAnalyzeImage = "analyze_image";
    inline constexpr const char* kTypeAnalyzeText  = "analyze_text";
    inline constexpr const char* kTypeCancel       = "cancel";
    inline constexpr const char* kTypePing         = "ping";
    // Well-known request type strings.
    inline constexpr const char* kTypeAnalyzeImage = "analyze_image";
    inline constexpr const char* kTypeAnalyzeText  = "analyze_text";
    inline constexpr const char* kTypeGenerate      = "generate";
    inline constexpr const char* kTypeCancel        = "cancel";
    inline constexpr const char* kTypePing          = "ping";

    inline constexpr uint32_t kMaxMessageBytes = 16u * 1024u * 1024u;
}
