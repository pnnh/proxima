#include "auth_interceptor.h"
#include "service_impl.h"

#include <grpcpp/grpcpp.h>
#include <spdlog/spdlog.h>

#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#if defined(_WIN32)
#  include <windows.h>
#else
#  include <pthread.h>
#  include <signal.h>
#endif

static std::string getEnv(const char* name, const char* fallback = "") {
    const char* value = std::getenv(name);
    return value ? value : fallback;
}

int main() {
    spdlog::set_level(spdlog::level::info);
    spdlog::info("magnetic server starting...");

    const std::string host = getEnv("MAGNETIC_HOST", "127.0.0.1");
    const std::string port = getEnv("MAGNETIC_PORT", "50051");
    const std::string authToken = getEnv("MAGNETIC_AUTH_TOKEN", "");
    const std::string clipModel = getEnv("MAGNETIC_CLIP_MODEL", "");
    const std::string address = host + ":" + port;

    std::vector<std::unique_ptr<grpc::experimental::ServerInterceptorFactoryInterface>>
        interceptors;
    if (!authToken.empty()) {
        interceptors.push_back(std::make_unique<magnetic::AuthInterceptorFactory>(authToken));
        spdlog::info("Auth token authentication enabled");
    } else {
        spdlog::warn("No MAGNETIC_AUTH_TOKEN set - running without authentication");
    }

    magnetic::MagneticServiceImpl service(authToken, clipModel);

    grpc::ServerBuilder builder;
    builder.AddListeningPort(address, grpc::InsecureServerCredentials());
    builder.RegisterService(&service);
    builder.experimental().SetInterceptorCreators(std::move(interceptors));

    auto server = builder.BuildAndStart();
    if (!server) {
        spdlog::error("Failed to start server on {}", address);
        return 1;
    }

    spdlog::info("magnetic gRPC server listening on {}", address);

#if defined(_WIN32)
    // On Windows, use SetConsoleCtrlHandler to intercept Ctrl+C / Ctrl+Break /
    // console-close events.  The handler runs on a dedicated OS thread, which
    // makes it safe to call grpc::Server::Shutdown() from there.
    static grpc::Server* g_server = server.get();
    SetConsoleCtrlHandler(
        [](DWORD ctrlType) -> BOOL {
            if (ctrlType == CTRL_C_EVENT     ||
                ctrlType == CTRL_BREAK_EVENT ||
                ctrlType == CTRL_CLOSE_EVENT ||
                ctrlType == CTRL_SHUTDOWN_EVENT) {
                spdlog::info("Shutting down...");
                g_server->Shutdown();
                return TRUE;
            }
            return FALSE;
        },
        TRUE);
    server->Wait();
#else
    // Block SIGTERM/SIGINT in all threads so they are delivered only to the
    // dedicated signal thread below. Calling server->Shutdown() from a
    // regular signal handler is not async-signal-safe and can deadlock.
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
