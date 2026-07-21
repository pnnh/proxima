#pragma once

#include <grpcpp/grpcpp.h>

#include <string>
#include <utility>

namespace magnetic {

// ServerInterceptor that validates x-auth-token metadata on every RPC.
// An empty expected token disables auth (dev mode).
class AuthInterceptor : public grpc::experimental::Interceptor {
public:
    explicit AuthInterceptor(grpc::experimental::ServerRpcInfo* info,
                             const std::string& expectedToken);
    void Intercept(grpc::experimental::InterceptorBatchMethods* methods) override;

private:
    grpc::experimental::ServerRpcInfo* info_;
    const std::string& expectedToken_;
};

class AuthInterceptorFactory
    : public grpc::experimental::ServerInterceptorFactoryInterface {
public:
    explicit AuthInterceptorFactory(std::string token)
        : token_(std::move(token)) {}

    grpc::experimental::Interceptor* CreateServerInterceptor(
        grpc::experimental::ServerRpcInfo* info) override {
        return new AuthInterceptor(info, token_);
    }

private:
    std::string token_;
};

} // namespace magnetic
