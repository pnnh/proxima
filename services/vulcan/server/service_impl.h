#pragma once

#include "vulcan.grpc.pb.h"
#include <grpcpp/grpcpp.h>

namespace vulcan {

class VulcanServiceImpl final : public ::vulcan::VulcanService::Service {
public:
    grpc::Status ConvertWebP(grpc::ServerContext*            ctx,
                             const ::vulcan::ConvertRequest* req,
                             ::vulcan::ConvertResponse*      resp) override;

    grpc::Status ConvertSvg(grpc::ServerContext*            ctx,
                            const ::vulcan::ConvertRequest* req,
                            ::vulcan::ConvertResponse*      resp) override;

    grpc::Status UpdateIndex(grpc::ServerContext*          ctx,
                              const ::vulcan::IndexRequest* req,
                              ::vulcan::IndexResponse*      resp) override;

    grpc::Status Search(grpc::ServerContext*           ctx,
                        const ::vulcan::SearchRequest* req,
                        ::vulcan::SearchResponse*      resp) override;
};

} // namespace vulcan
