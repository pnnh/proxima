#include "service_impl.h"
#include "../converter/webp_converter.h"
#include "../converter/svg_converter.h"
#include "../converter/unicode_utils.h"
#include "index_service.h"
#include "search_service.h"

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

grpc::Status VulcanServiceImpl::UpdateIndex(
    grpc::ServerContext*,
    const ::vulcan::IndexRequest* req,
    ::vulcan::IndexResponse*      resp)
{
    const UpdateIndexResult result = vulcan::UpdateIndex(req->location_path());

    resp->set_success(result.success);
    resp->set_error_code(result.error_code);
    resp->set_message(result.message);
    resp->set_indexed_file_count(result.indexed_file_count);
    return grpc::Status::OK;
}

grpc::Status VulcanServiceImpl::Search(
    grpc::ServerContext*,
    const ::vulcan::SearchRequest* req,
    ::vulcan::SearchResponse*      resp)
{
    SearchQuery query;
    query.location_path = req->location_path();
    query.sub_dir        = req->sub_dir();
    query.keyword         = req->keyword();
    query.sort_by         = req->sort_by();
    query.ascending        = req->ascending();

    const SearchQueryResult result = vulcan::Search(query);

    resp->set_success(result.success);
    resp->set_error_code(result.error_code);
    resp->set_message(result.message);
    resp->set_has_more(result.has_more);
    resp->set_index_in_progress(result.index_in_progress);
    for (const auto& item : result.items) {
        *resp->add_items() = item;
    }
    return grpc::Status::OK;
}

} // namespace vulcan
