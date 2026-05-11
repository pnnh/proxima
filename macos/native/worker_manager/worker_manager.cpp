// XPC client connecting to KeplerWorker.xpc.
// Uses the low-level C XPC API so this .cpp file needs no ObjC runtime.
#include "worker_manager.h"
#include <xpc/xpc.h>
#include <atomic>
#include <mutex>
#include "common/ipc/ipc_protocol.h"

static constexpr const char* kServiceName = "com.proxima.kepler.worker";

static xpc_connection_t  g_conn{nullptr};
static CrashCallback     g_crashCallback{nullptr};
static void*             g_crashCtx{nullptr};
static std::atomic<bool> g_running{false};
static std::mutex        g_mutex;

void WorkerManagerStart(void)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_conn) return;

    g_conn = xpc_connection_create(kServiceName, nullptr);
    xpc_connection_set_event_handler(g_conn, ^(xpc_object_t event) {
        if (xpc_get_type(event) == XPC_TYPE_ERROR) {
            g_running.store(false);
            if (g_crashCallback) g_crashCallback(g_crashCtx);
        }
    });
    xpc_connection_resume(g_conn);
    g_running.store(true);
}

void WorkerManagerStop(void)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_conn) return;
    g_crashCallback = nullptr;
    g_crashCtx = nullptr;
    xpc_connection_cancel(g_conn);
    xpc_release(g_conn);
    g_conn = nullptr;
    g_running.store(false);
}

void WorkerManagerGenerate(const char* prompt, GenerateCallback cb, void* ctx)
{
    xpc_connection_t conn;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        conn = g_conn;
    }
    if (!conn) {
        if (cb) cb(nullptr, "WorkerManager not started", ctx);
        return;
    }

    xpc_object_t msg = xpc_dictionary_create(nullptr, nullptr, 0);
    xpc_dictionary_set_string(msg, "type", ProximaIpc::kTypeGenerate);
    xpc_dictionary_set_string(msg, "data", prompt ? prompt : "");

    xpc_connection_send_message_with_reply(conn, msg, nullptr, ^(xpc_object_t reply) {
        if (xpc_get_type(reply) == XPC_TYPE_ERROR) {
            cb(nullptr, "XPC connection error", ctx);
            return;
        }
        if (xpc_dictionary_get_bool(reply, "ok")) {
            cb(xpc_dictionary_get_string(reply, "result"), nullptr, ctx);
        } else {
            const char* err = xpc_dictionary_get_string(reply, "error");
            cb(nullptr, err ? err : "unknown error", ctx);
        }
    });
    xpc_release(msg);
}

bool WorkerManagerIsRunning(void)
{
    return g_running.load();
}

void WorkerManagerSetCrashCallback(CrashCallback cb, void* ctx)
{
    g_crashCallback = cb;
    g_crashCtx = ctx;
}
