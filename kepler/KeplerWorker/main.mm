// main.mm — ObjC++ entry point for KeplerWorker XPC Service.
// Keeps msgpack-using code in xpc_handler.cpp to avoid ObjC nil/msgpack conflict.
#include <xpc/xpc.h>
#include <spdlog/spdlog.h>

#include "xpc_handler.h"
#include "common/services/model_loader/model_loader.h"

// ---------------------------------------------------------------------------
// Inference (placeholder — real implementation in proxima-f5m)
// ---------------------------------------------------------------------------

static void TryLoadDefaultModel()
{
    const WorkerAI::Backend backend = WorkerAI::DetectBestBackend();
    spdlog::info("[KeplerWorker] Backend: {}", WorkerAI::BackendName(backend));
    try
    {
        GetLoader().Load("text-model.gguf", backend);
        spdlog::info("[KeplerWorker] Default model loaded");
    }
    catch (const std::exception& ex)
    {
        spdlog::warn("[KeplerWorker] Default model not found: {}", ex.what());
    }
}

// ---------------------------------------------------------------------------
// Connection handler — xpc_main requires a C function pointer (macOS 26 SDK)
// ---------------------------------------------------------------------------

static void HandleConnection(xpc_connection_t connection)
{
    xpc_connection_set_event_handler(connection, ^(xpc_object_t event) {
        KWHandleMessage((__bridge void*)connection, (__bridge void*)event);
    });
    xpc_connection_resume(connection);
    spdlog::debug("[KeplerWorker] peer connection accepted");
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

int main(int, char**)
{
    spdlog::set_level(spdlog::level::debug);
    spdlog::info("[KeplerWorker] Starting");
    TryLoadDefaultModel();
    xpc_main(HandleConnection);
}
