// XPC client connecting to KeplerWorker.xpc.
// Uses the low-level C XPC API so this .cpp file needs no ObjC runtime.
#include "worker_manager.h"
#include <xpc/xpc.h>
#include <atomic>
#include <mutex>
#include <string>
#include "gravity/ipc/ipc_protocol.h"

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
            // Capture callback and ctx under mutex to avoid race with WorkerManagerStop.
            CrashCallback cb = nullptr;
            void* ctx = nullptr;
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                cb  = g_crashCallback;
                ctx = g_crashCtx;
            }
            // Dispatch to main queue: the Swift callback relies on @MainActor
            // isolation; calling it directly from the XPC queue triggers a
            // Swift runtime EXC_BREAKPOINT.
            if (cb) {
                dispatch_async(dispatch_get_main_queue(), ^{ cb(ctx); });
            }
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

void WorkerManagerLoadModel(const char* filename, LoadModelCallback cb, void* ctx)
{
    xpc_connection_t conn;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        conn = g_conn;
    }
    if (!conn) {
        if (cb) dispatch_async(dispatch_get_main_queue(), ^{ cb("WorkerManager not started", ctx); });
        return;
    }

    xpc_object_t msg = xpc_dictionary_create(nullptr, nullptr, 0);
    xpc_dictionary_set_string(msg, "type", ProximaIpc::kTypeLoadModel);
    xpc_dictionary_set_string(msg, "data", filename ? filename : "");

    xpc_connection_send_message_with_reply(conn, msg, nullptr, ^(xpc_object_t reply) {
        if (xpc_get_type(reply) == XPC_TYPE_ERROR) {
            dispatch_async(dispatch_get_main_queue(), ^{ if (cb) cb("XPC connection error", ctx); });
            return;
        }
        if (xpc_dictionary_get_bool(reply, "ok")) {
            dispatch_async(dispatch_get_main_queue(), ^{ if (cb) cb(nullptr, ctx); });
        } else {
            const char* err = xpc_dictionary_get_string(reply, "error");
            std::string errCopy = err ? err : "unknown error";
            dispatch_async(dispatch_get_main_queue(), ^{ if (cb) cb(errCopy.c_str(), ctx); });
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
