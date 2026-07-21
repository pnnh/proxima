#include "service_impl.h"
#include "../converter/webp_converter.h"
#include "../converter/svg_converter.h"
#include "../converter/unicode_utils.h"

#include <filesystem>
#include <spdlog/spdlog.h>

namespace vulcan {

namespace {
bool ensureParentDir(const std::string& path, std::string& out_error) {
    try {
#ifdef _WIN32
        std::filesystem::create_directories(
            std::filesystem::path(Utf8ToWide(path)).parent_path());
#else
        std::filesystem::create_directories(
            std::filesystem::path(path).parent_path());
#endif
        return true;
    } catch (const std::exception& e) {
        out_error = std::string("Failed to create output dir: ") + e.what();
        return false;
    }
}
} // namespace

grpc::Status VulcanServiceImpl::ConvertWebP(
    grpc::ServerContext*,
    const ::vulcan::ConvertRequest* req,
    ::vulcan::ConvertResponse*      resp)
{
    if (req->source_path().empty() || req->dest_path().empty()) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT,
                            "source_path and dest_path are required");
    }

    std::string err;
    if (!ensureParentDir(req->dest_path(), err)) {
        resp->set_success(false);
        resp->set_message(err);
        return grpc::Status::OK;
    }

    const bool ok = ConvertWebPToPng(req->source_path(), req->dest_path(), err);
    resp->set_success(ok);
    if (!ok) resp->set_message(err);
    spdlog::info("[vulcan] ConvertWebP {} -> {} : {}",
                 req->source_path(), req->dest_path(), ok ? "ok" : err);
    return grpc::Status::OK;
}

grpc::Status VulcanServiceImpl::ConvertSvg(
    grpc::ServerContext*,
    const ::vulcan::ConvertRequest* req,
    ::vulcan::ConvertResponse*      resp)
{
    if (req->source_path().empty() || req->dest_path().empty()) {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT,
                            "source_path and dest_path are required");
    }

    std::string err;
    if (!ensureParentDir(req->dest_path(), err)) {
        resp->set_success(false);
        resp->set_message(err);
        return grpc::Status::OK;
    }

    const bool ok = ConvertSvgToPng(req->source_path(), req->dest_path(), 256, 256, err);
    resp->set_success(ok);
    if (!ok) resp->set_message(err);
    spdlog::info("[vulcan] ConvertSvg  {} -> {} : {}",
                 req->source_path(), req->dest_path(), ok ? "ok" : err);
    return grpc::Status::OK;
}

} // namespace vulcan
