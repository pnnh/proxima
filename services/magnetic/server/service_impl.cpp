#include "service_impl.h"

#include <filesystem>
#include <sstream>
#include <unordered_set>
#include <utility>

namespace magnetic {

MagneticServiceImpl::MagneticServiceImpl(std::string authToken, std::string clipModelPath)
    : authToken_(std::move(authToken))
    , clipModelPath_(std::move(clipModelPath)) {}

bool MagneticServiceImpl::checkAuth(grpc::ServerContext* ctx) {
    if (authToken_.empty()) {
        return true;
    }

    const auto& meta = ctx->client_metadata();
    const auto it = meta.find("x-auth-token");
    if (it == meta.end()) {
        return false;
    }

    return std::string(it->second.data(), it->second.size()) == authToken_;
}

static constexpr int kMaxTokensLimit = 4096;

grpc::Status MagneticServiceImpl::Chat(grpc::ServerContext* ctx,
                                       const ::magnetic::ChatRequest* req,
                                       grpc::ServerWriter<::magnetic::ChatChunk>* writer) {
    if (!checkAuth(ctx)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "invalid auth token");
    }
    if (req->max_tokens() > kMaxTokensLimit) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT,
                            "max_tokens exceeds limit of " + std::to_string(kMaxTokensLimit));
    }

    std::lock_guard<std::mutex> lock(loaderMutex_);
    if (!loader_.IsLoaded()) {
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, "no model loaded");
    }

    const int maxTokens = req->max_tokens() > 0 ? req->max_tokens() : 512;
    const std::string result = WorkerAI::DoInference(
        loader_.Model(), loader_.Context(), req->prompt(), maxTokens);

    std::istringstream iss(result);
    std::string word;
    while (std::getline(iss, word, ' ')) {
        if (ctx->IsCancelled()) {
            break;
        }
        ::magnetic::ChatChunk chunk;
        chunk.set_token(word + " ");
        if (!writer->Write(chunk)) {
            break;
        }
    }

    ::magnetic::ChatChunk finalChunk;
    finalChunk.set_is_final(true);
    writer->Write(finalChunk);
    return grpc::Status::OK;
}

grpc::Status MagneticServiceImpl::Generate(grpc::ServerContext* ctx,
                                           const ::magnetic::GenerateRequest* req,
                                           grpc::ServerWriter<::magnetic::GenerateChunk>* writer) {
    if (!checkAuth(ctx)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "invalid auth token");
    }
    if (req->max_tokens() > kMaxTokensLimit) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT,
                            "max_tokens exceeds limit of " + std::to_string(kMaxTokensLimit));
    }

    std::lock_guard<std::mutex> lock(loaderMutex_);

    // If a specific model is requested and differs from what is currently loaded,
    // auto-unload the old model and load the requested one.
    if (!req->model_name().empty()) {
        if (!loader_.IsLoaded() || loadedModelPath_ != req->model_name()) {
            try {
                const auto backend = WorkerAI::DetectBestBackend();
                spdlog::info("Generate: auto-loading model {} with backend {}",
                             req->model_name(), WorkerAI::BackendName(backend));
                // loader_.Load() calls Unload() internally.
                loader_.Load(req->model_name(), backend);
                loadedModelPath_ = req->model_name();
            } catch (const std::exception& e) {
                loadedModelPath_.clear();
                spdlog::error("Generate: failed to auto-load {}: {}", req->model_name(), e.what());
                return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION,
                                    "Failed to load model: " + std::string(e.what()));
            }
        }
    } else if (!loader_.IsLoaded()) {
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, "no model loaded");
    }

    const int maxTokens = req->max_tokens() > 0 ? req->max_tokens() : 512;
    const std::string result = WorkerAI::DoInference(
        loader_.Model(), loader_.Context(), req->prompt(), maxTokens);

    std::istringstream iss(result);
    std::string word;
    while (std::getline(iss, word, ' ')) {
        if (ctx->IsCancelled()) {
            break;
        }
        ::magnetic::GenerateChunk chunk;
        chunk.set_token(word + " ");
        if (!writer->Write(chunk)) {
            break;
        }
    }

    ::magnetic::GenerateChunk finalChunk;
    finalChunk.set_is_final(true);
    writer->Write(finalChunk);
    return grpc::Status::OK;
}

grpc::Status MagneticServiceImpl::LoadModel(grpc::ServerContext* ctx,
                                            const ::magnetic::LoadModelRequest* req,
                                            ::magnetic::LoadModelResponse* resp) {
    if (!checkAuth(ctx)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "invalid auth token");
    }
    if (req->model_path().empty()) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "model_path is required");
    }

    std::lock_guard<std::mutex> lock(loaderMutex_);

    // If the same model is already loaded, skip reloading.
    if (loader_.IsLoaded() && loadedModelPath_ == req->model_path()) {
        resp->set_success(true);
        resp->set_message("Model already loaded: " + req->model_path());
        spdlog::info("LoadModel: {} already loaded, skipping", req->model_path());
        return grpc::Status::OK;
    }

    try {
        const auto backend = WorkerAI::DetectBestBackend();
        spdlog::info("LoadModel: loading {} with backend {}",
                     req->model_path(),
                     WorkerAI::BackendName(backend));
        // loader_.Load() calls Unload() first, so any existing model is released.
        loader_.Load(req->model_path(), backend);
        loadedModelPath_ = req->model_path();
        resp->set_success(true);
        resp->set_message("Model loaded: " + req->model_path());
    } catch (const std::exception& e) {
        loadedModelPath_.clear();
        resp->set_success(false);
        resp->set_message(e.what());
        spdlog::error("LoadModel failed: {}", e.what());
    }
    return grpc::Status::OK;
}

grpc::Status MagneticServiceImpl::UnloadModel(grpc::ServerContext* ctx,
                                              const ::magnetic::UnloadModelRequest*,
                                              ::magnetic::UnloadModelResponse* resp) {
    if (!checkAuth(ctx)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "invalid auth token");
    }

    std::lock_guard<std::mutex> lock(loaderMutex_);
    loader_.Unload();
    loadedModelPath_.clear();
    resp->set_success(true);
    spdlog::info("UnloadModel: model unloaded");
    return grpc::Status::OK;
}

grpc::Status MagneticServiceImpl::AnalyzeImage(grpc::ServerContext* ctx,
                                               const ::magnetic::AnalyzeImageRequest* req,
                                               ::magnetic::AnalyzeImageResponse* resp) {
    if (!checkAuth(ctx)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "invalid auth token");
    }
    if (req->image_path().empty()) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "image_path is required");
    }
    if (clipModelPath_.empty()) {
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION,
                            "MAGNETIC_CLIP_MODEL is not configured");
    }

    std::lock_guard<std::mutex> lock(loaderMutex_);
    if (!loader_.IsLoaded()) {
        return grpc::Status(grpc::StatusCode::FAILED_PRECONDITION, "no model loaded");
    }

    const std::string prompt = req->prompt().empty() ? "Describe this image." : req->prompt();
    const std::string result = WorkerAI::AnalyzeImageLLaVA(
        loader_.Model(),
        loader_.Context(),
        std::filesystem::path(req->image_path()),
        prompt,
        clipModelPath_);
    resp->set_result(result);
    return grpc::Status::OK;
}

grpc::Status MagneticServiceImpl::GetStatus(grpc::ServerContext*,
                                            const ::magnetic::StatusRequest*,
                                            ::magnetic::StatusResponse* resp) {
    std::lock_guard<std::mutex> lock(loaderMutex_);
    resp->set_ready(loader_.IsLoaded());
    resp->set_model_name(loadedModelPath_);
    resp->set_version("0.1.0");
    return grpc::Status::OK;
}

grpc::Status MagneticServiceImpl::ListModels(grpc::ServerContext* ctx,
                                             const ::magnetic::ListModelsRequest* req,
                                             ::magnetic::ListModelsResponse* resp) {
    if (!checkAuth(ctx)) {
        return grpc::Status(grpc::StatusCode::UNAUTHENTICATED, "invalid auth token");
    }

    std::lock_guard<std::mutex> lock(loaderMutex_);

    // Scan all candidate directories for model files.
    const auto candidates = WorkerAI::ModelLoader::CandidateDirectories();
    std::unordered_set<std::string> seen;

    for (const auto& dir : candidates) {
        std::error_code ec;
        if (!std::filesystem::exists(dir, ec) || ec) continue;

        try {
            for (const auto& entry : std::filesystem::directory_iterator(dir)) {
                if (!entry.is_regular_file()) continue;

                const auto& path = entry.path();
                const auto ext = path.extension().string();
                if (ext != ".gguf" && ext != ".bin") continue;

                std::error_code ce;
                const auto canonical = std::filesystem::canonical(path, ce);
                const std::string absPath = ce ? path.string() : canonical.string();
                if (!seen.insert(absPath).second) continue; // skip duplicates

                auto* info = resp->add_models();
                info->set_name(path.stem().string());
                info->set_path(absPath);
                info->set_size_bytes(static_cast<int64_t>(entry.file_size()));
            }
        } catch (const std::filesystem::filesystem_error& e) {
            spdlog::warn("ListModels: failed to scan {}: {}", dir.string(), e.what());
        }
    }

    return grpc::Status::OK;
}

} // namespace magnetic
