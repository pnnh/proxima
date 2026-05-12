// Pure C++ — no Objective-C headers.
// msgpack payload encoding is added in proxima-uq0; messages use plain XPC
// string keys for now, matching the WorkerManager client stub.
#include "xpc_handler.h"
#include <xpc/xpc.h>
#include <spdlog/spdlog.h>
#include <string>

#include "common/ipc/ipc_protocol.h"
#include "common/services/model_loader/analysis_engine.h"

WorkerAI::ModelLoader& GetLoader()
{
    static WorkerAI::ModelLoader loader;
    return loader;
}

void KWTryLoadDefaultModel(void)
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

void KWHandleMessage(void* peer_ptr, void* event_ptr)
{
    xpc_connection_t peer  = reinterpret_cast<xpc_connection_t>(peer_ptr);
    xpc_object_t     event = reinterpret_cast<xpc_object_t>(event_ptr);

    if (xpc_get_type(event) == XPC_TYPE_ERROR)
    {
        spdlog::warn("[KeplerWorker] peer error");
        return;
    }

    // Stub: read type as plain XPC string key.
    // proxima-f5m replaces this with msgpack payload decoding.
    const char* msgType = xpc_dictionary_get_string(event, "type");
    if (!msgType) return;

    xpc_object_t reply = xpc_dictionary_create_reply(event);
    if (!reply) return;

    if (std::string(msgType) == ProximaIpc::kTypePing)
    {
        xpc_dictionary_set_bool(reply, "ok", true);
    }
    else if (std::string(msgType) == ProximaIpc::kTypeLoadModel)
    {
        const char* filename = xpc_dictionary_get_string(event, "data");
        if (!filename || filename[0] == '\0')
        {
            xpc_dictionary_set_bool(reply, "ok", false);
            xpc_dictionary_set_string(reply, "error", "missing filename");
        }
        else
        {
            try
            {
                const WorkerAI::Backend backend = WorkerAI::DetectBestBackend();
                GetLoader().Load(std::string(filename), backend);
                spdlog::info("[KeplerWorker] Loaded model: {}", filename);
                xpc_dictionary_set_bool(reply, "ok", true);
            }
            catch (const std::exception& ex)
            {
                spdlog::warn("[KeplerWorker] Load model failed: {}", ex.what());
                xpc_dictionary_set_bool(reply, "ok", false);
                xpc_dictionary_set_string(reply, "error", ex.what());
            }
        }
    }
    else if (std::string(msgType) == ProximaIpc::kTypeGenerate)
    {
        auto& loader = GetLoader();
        if (!loader.IsLoaded())
        {
            xpc_dictionary_set_bool(reply, "ok", false);
            xpc_dictionary_set_string(reply, "error", "No model loaded");
        }
        else
        {
            const char* prompt = xpc_dictionary_get_string(event, "data");
            try
            {
                std::string result = WorkerAI::DoInference(
                    loader.Model(), loader.Context(),
                    prompt ? prompt : "", 512);
                xpc_dictionary_set_bool(reply, "ok", true);
                xpc_dictionary_set_string(reply, "result", result.c_str());
            }
            catch (const std::exception& ex)
            {
                xpc_dictionary_set_bool(reply, "ok", false);
                xpc_dictionary_set_string(reply, "error", ex.what());
            }
        }
    }
    else
    {
        xpc_dictionary_set_bool(reply, "ok", false);
        xpc_dictionary_set_string(reply, "error", "unknown request type");
    }

    xpc_connection_send_message(peer, reply);
    xpc_release(reply);
}
