#pragma once

#include "service.grpc.pb.h"
#include "../model_loader/analysis_engine.h"
#include "../model_loader/model_loader.h"

#include <grpcpp/grpcpp.h>
#include <spdlog/spdlog.h>

#include <mutex>
#include <string>

namespace magnetic {

class MagneticServiceImpl final : public ::magnetic::MagneticService::Service {
public:
    explicit MagneticServiceImpl(std::string authToken, std::string clipModelPath);

    grpc::Status Chat(grpc::ServerContext* ctx,
                      const ::magnetic::ChatRequest* req,
                      grpc::ServerWriter<::magnetic::ChatChunk>* writer) override;

    grpc::Status Generate(grpc::ServerContext* ctx,
                          const ::magnetic::GenerateRequest* req,
                          grpc::ServerWriter<::magnetic::GenerateChunk>* writer) override;

    grpc::Status LoadModel(grpc::ServerContext* ctx,
                           const ::magnetic::LoadModelRequest* req,
                           ::magnetic::LoadModelResponse* resp) override;

    grpc::Status UnloadModel(grpc::ServerContext* ctx,
                             const ::magnetic::UnloadModelRequest* req,
                             ::magnetic::UnloadModelResponse* resp) override;

    grpc::Status AnalyzeImage(grpc::ServerContext* ctx,
                              const ::magnetic::AnalyzeImageRequest* req,
                              ::magnetic::AnalyzeImageResponse* resp) override;

    grpc::Status GetStatus(grpc::ServerContext* ctx,
                           const ::magnetic::StatusRequest* req,
                           ::magnetic::StatusResponse* resp) override;

    grpc::Status ListModels(grpc::ServerContext* ctx,
                            const ::magnetic::ListModelsRequest* req,
                            ::magnetic::ListModelsResponse* resp) override;

private:
    bool checkAuth(grpc::ServerContext* ctx);

    std::string authToken_;
    std::string clipModelPath_;
    std::string loadedModelPath_;
    WorkerAI::ModelLoader loader_;
    std::mutex loaderMutex_;
};

} // namespace magnetic
