#include "service_impl.h"

#include <grpcpp/grpcpp.h>
#include <spdlog/spdlog.h>

#include <cstdlib>
#include <memory>
#include <string>
#include <thread>

#if defined(_WIN32)
#  include <windows.h>
#else
#  include <pthread.h>
#  include <signal.h>
#endif

static std::string getEnv(const char* name, const char* fallback = "") {
    const char* v = std::getenv(name);
    return v ? v : fallback;
}

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::info("vulcan server starting...");

    const std::string host    = getEnv("VULCAN_HOST", "127.0.0.1");
    const std::string port    = getEnv("VULCAN_PORT", "50052");
    const std::string address = host + ":" + port;

    vulcan::VulcanServiceImpl service;

    grpc::ServerBuilder builder;
    builder.AddListeningPort(address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);

    auto server = builder.BuildAndStart();
    if (!server) {
        spdlog::error("Failed to start server on {}", address);
        return 1;
    }
    spdlog::info("vulcan gRPC server listening on {}", address);

#if defined(_WIN32)
    static grpc::Server* g_server = server.get();
    SetConsoleCtrlHandler(
        [](DWORD ct) -> BOOL {
            if (ct == CTRL_C_EVENT     ||
                ct == CTRL_BREAK_EVENT ||
                ct == CTRL_CLOSE_EVENT ||
                ct == CTRL_SHUTDOWN_EVENT) {
                spdlog::info("Shutting down...");
                g_server->Shutdown();
                return TRUE;
            }
            return FALSE;
        }, TRUE);
    server->Wait();
#else
    sigset_t sigset;
    sigemptyset(&sigset);
    sigaddset(&sigset, SIGTERM);
    sigaddset(&sigset, SIGINT);
    pthread_sigmask(SIG_BLOCK, &sigset, nullptr);

    std::thread sigThread([&server, &sigset]() {
        int sig = 0;
        sigwait(&sigset, &sig);
        spdlog::info("Shutting down...");
        server->Shutdown();
    });

    server->Wait();
    sigThread.join();
#endif

    spdlog::info("Server stopped.");
    return 0;
}
