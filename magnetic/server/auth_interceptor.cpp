#include "auth_interceptor.h"

#include <spdlog/spdlog.h>

namespace magnetic {

AuthInterceptor::AuthInterceptor(grpc::experimental::ServerRpcInfo* info,
                                 const std::string& expectedToken)
    : info_(info), expectedToken_(expectedToken) {}

void AuthInterceptor::Intercept(grpc::experimental::InterceptorBatchMethods* methods) {
    if (methods->QueryInterceptionHookPoint(
            grpc::experimental::InterceptionHookPoints::PRE_SEND_INITIAL_METADATA)) {
        methods->Proceed();
        return;
    }

    if (methods->QueryInterceptionHookPoint(
            grpc::experimental::InterceptionHookPoints::POST_RECV_INITIAL_METADATA)) {
        if (!expectedToken_.empty()) {
            auto* meta = methods->GetRecvInitialMetadata();
            if (meta) {
                auto it = meta->find("x-auth-token");
                const bool valid = it != meta->end()
                    && std::string(it->second.data(), it->second.length()) == expectedToken_;
                if (!valid) {
                    if (info_ && info_->method()) {
                        spdlog::warn("AuthInterceptor: rejected request to {} - invalid token",
                                     info_->method());
                    } else {
                        spdlog::warn("AuthInterceptor: rejected request - invalid token");
                    }
                    // Full RPC hijacking is intentionally deferred; service_impl
                    // returns UNAUTHENTICATED for protected methods.
                }
            }
        }
        methods->Proceed();
        return;
    }

    methods->Proceed();
}

} // namespace magnetic
