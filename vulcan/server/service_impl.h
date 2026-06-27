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
};

} // namespace vulcan
