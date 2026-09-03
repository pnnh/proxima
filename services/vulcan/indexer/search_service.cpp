#include "search_service.h"

#include <sqlite3.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <filesystem>

namespace fs = std::filesystem;

namespace vulcan {

namespace {

const char* kVulcanDirName = ".vulcan";
const char* kIndexDbName   = "index.sqlite";

std::string toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

/// Escapes '%', '_' and the escape character itself so the keyword is
/// matched as a literal substring (spec.md Edge Cases: special characters in
/// the keyword must not be interpreted as SQL LIKE wildcards).
std::string escapeLikePattern(const std::string& raw) {
    std::string out;
    out.reserve(raw.size() + 8);
    for (char c : raw) {
        if (c == '%' || c == '_' || c == '\\') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

std::string sortColumn(const std::string& sortBy) {
    if (sortBy == "size")     return "size";
    if (sortBy == "modified") return "modified_time";
    if (sortBy == "kind")     return "kind";
    return "name_lower";
}

std::string readMetaStatus(sqlite3* db) {
    sqlite3_stmt* stmt = nullptr;
    std::string status;
    if (sqlite3_prepare_v2(db, "SELECT value FROM meta WHERE key = 'status';", -1, &stmt, nullptr)
        == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char* text = sqlite3_column_text(stmt, 0);
            if (text) status = reinterpret_cast<const char*>(text);
        }
        sqlite3_finalize(stmt);
    }
    return status;
}

} // namespace

SearchQueryResult Search(const SearchQuery& query) {
    SearchQueryResult result;

    if (query.location_path.empty() || query.keyword.empty()) {
        result.error_code = ERROR_CODE_INVALID_ARGUMENT;
        result.message     = "location_path and keyword are required";
        return result;
    }

    fs::path dbPath = fs::path(query.location_path) / kVulcanDirName / kIndexDbName;
    if (!fs::exists(dbPath)) {
        result.error_code = ERROR_CODE_INDEX_NOT_READY;
        result.message     = "index has not been built for this location yet";
        return result;
    }

    sqlite3* db = nullptr;
    if (sqlite3_open_v2(dbPath.string().c_str(), &db, SQLITE_OPEN_READONLY, nullptr) != SQLITE_OK) {
        result.error_code = ERROR_CODE_INTERNAL_ERROR;
        result.message     = db ? sqlite3_errmsg(db) : "failed to open index database";
        if (db) sqlite3_close(db);
        return result;
    }

    std::string status = readMetaStatus(db);
    if (status == "in_progress") {
        result.index_in_progress = true;
        result.success            = true;
        sqlite3_close(db);
        return result;
    }
    if (status.empty() || status == "failed") {
        result.error_code = ERROR_CODE_INDEX_NOT_READY;
        result.message     = status == "failed" ? "last index attempt failed" : "index is not ready";
        sqlite3_close(db);
        return result;
    }

    const bool hasSubDir = !query.sub_dir.empty();
    std::string sql =
        "SELECT relative_path, name, is_directory, size, modified_time, kind FROM files "
        "WHERE name_lower LIKE ?1 ESCAPE '\\' ";
    if (hasSubDir) {
        sql += "AND (relative_path = ?2 OR relative_path LIKE ?2 || '/%') ";
    }
    sql += "ORDER BY " + sortColumn(query.sort_by) + (query.ascending ? " ASC" : " DESC") +
           " LIMIT " + std::to_string(kMaxSearchResults + 1) + ";";

    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        result.error_code = ERROR_CODE_INTERNAL_ERROR;
        result.message     = sqlite3_errmsg(db);
        sqlite3_close(db);
        return result;
    }

    std::string pattern = "%" + escapeLikePattern(toLower(query.keyword)) + "%";
    sqlite3_bind_text(stmt, 1, pattern.c_str(), -1, SQLITE_TRANSIENT);
    if (hasSubDir) {
        sqlite3_bind_text(stmt, 2, query.sub_dir.c_str(), -1, SQLITE_TRANSIENT);
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        if (static_cast<int>(result.items.size()) == kMaxSearchResults) {
            result.has_more = true;
            break;
        }
        SearchResultItem item;
        item.set_relative_path(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
        item.set_name(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1)));
        item.set_is_directory(sqlite3_column_int(stmt, 2) != 0);
        item.set_size(sqlite3_column_int64(stmt, 3));
        item.set_modified_time(sqlite3_column_int64(stmt, 4));
        const unsigned char* kind = sqlite3_column_text(stmt, 5);
        if (kind) item.set_kind(reinterpret_cast<const char*>(kind));
        result.items.push_back(std::move(item));
    }
    sqlite3_finalize(stmt);
    sqlite3_close(db);

    result.success    = true;
    result.error_code = ERROR_CODE_OK;
    return result;
}

} // namespace vulcan
