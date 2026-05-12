#include "auth_interceptor.h"
#include "service_impl.h"

#include <grpcpp/grpcpp.h>
#include <spdlog/spdlog.h>

#include <csignal>
#include <cstdlib>
#include <functional>
#include <memory>
#include <string>
#include <vector>

static std::function<void()> g_shutdown;

static void signalHandler(int) {
    if (g_shutdown) {
        g_shutdown();
    }
}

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

    g_shutdown = [&]() {
        spdlog::info("Shutting down...");
        server->Shutdown();
    };
    std::signal(SIGTERM, signalHandler);
    std::signal(SIGINT, signalHandler);

    server->Wait();
    spdlog::info("Server stopped.");
    return 0;
}
