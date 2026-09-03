#include "index_service.h"

#include <sqlite3.h>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>

namespace fs = std::filesystem;

namespace vulcan {

namespace {

const char* kVulcanDirName = ".vulcan";
const char* kIndexDbName   = "index.sqlite";

// One mutex per location_path so concurrent UpdateIndex calls for the same
// location serialize instead of racing on the same sqlite file, while calls
// for different locations proceed independently.
std::mutex g_locksMutex;
std::unordered_map<std::string, std::unique_ptr<std::mutex>> g_locationLocks;

std::mutex& lockFor(const std::string& locationPath) {
    std::lock_guard<std::mutex> guard(g_locksMutex);
    auto it = g_locationLocks.find(locationPath);
    if (it == g_locationLocks.end()) {
        it = g_locationLocks.emplace(locationPath, std::make_unique<std::mutex>()).first;
    }
    return *it->second;
}

std::string toLower(const std::string& s) {
    std::string out = s;
    std::transform(out.begin(), out.end(), out.begin(),
                    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return out;
}

/// Best-effort human-readable "kind" string. vulcan is a portable C++
/// service with no access to macOS Launch Services metadata, so this is a
/// simplified extension-based mapping rather than a system-native kind
/// description (Kepler's own local directory browsing already gets the
/// system-native description via URLResourceValues; search results use this
/// simpler cross-platform equivalent).
std::string kindForEntry(bool isDirectory, const fs::path& path) {
    if (isDirectory) return "Folder";
    std::string ext = toLower(path.extension().string());
    static const std::map<std::string, std::string> kExtKinds = {
        {".txt", "Text File"},   {".md", "Markdown Document"},
        {".pdf", "PDF Document"}, {".png", "PNG Image"},
        {".jpg", "JPEG Image"},   {".jpeg", "JPEG Image"},
        {".gif", "GIF Image"},    {".svg", "SVG Image"},
        {".webp", "WebP Image"},  {".json", "JSON Document"},
        {".zip", "Zip Archive"},  {".mp3", "MP3 Audio"},
        {".mp4", "MP4 Video"},
    };
    auto it = kExtKinds.find(ext);
    if (it != kExtKinds.end()) return it->second;
    return ext.empty() ? "File" : ext.substr(1) + " File";
}

int64_t toUnixSeconds(const fs::file_time_type& t) {
    auto sys = fs::file_time_type::clock::to_sys(t);
    return static_cast<int64_t>(std::chrono::duration_cast<std::chrono::seconds>(
        sys.time_since_epoch()).count());
}

bool execSql(sqlite3* db, const char* sql, std::string& errOut) {
    char* errMsg = nullptr;
    if (sqlite3_exec(db, sql, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        errOut = errMsg ? errMsg : "sqlite exec failed";
        sqlite3_free(errMsg);
        return false;
    }
    return true;
}

bool ensureSchema(sqlite3* db, std::string& errOut) {
    static const char* kSchema =
        "CREATE TABLE IF NOT EXISTS files ("
        "  id INTEGER PRIMARY KEY,"
        "  relative_path TEXT NOT NULL UNIQUE,"
        "  parent_relative_path TEXT NOT NULL,"
        "  name TEXT NOT NULL,"
        "  name_lower TEXT NOT NULL,"
        "  is_directory INTEGER NOT NULL,"
        "  size INTEGER,"
        "  modified_time INTEGER,"
        "  kind TEXT"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_files_name_lower ON files(name_lower);"
        "CREATE INDEX IF NOT EXISTS idx_files_parent ON files(parent_relative_path);"
        "CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT);";
    return execSql(db, kSchema, errOut);
}

bool setMetaStatus(sqlite3* db, const std::string& status, std::string& errOut) {
    sqlite3_stmt* stmt = nullptr;
    static const char* kSql =
        "INSERT INTO meta(key, value) VALUES('status', ?1) "
        "ON CONFLICT(key) DO UPDATE SET value = excluded.value;";
    if (sqlite3_prepare_v2(db, kSql, -1, &stmt, nullptr) != SQLITE_OK) {
        errOut = sqlite3_errmsg(db);
        return false;
    }
    sqlite3_bind_text(stmt, 1, status.c_str(), -1, SQLITE_TRANSIENT);
    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    if (!ok) errOut = sqlite3_errmsg(db);
    sqlite3_finalize(stmt);
    return ok;
}

/// Opens (creating if needed) the sqlite index for `locationPath`. Returns
/// nullptr and sets `readonly` when the `.vulcan` directory cannot be
/// created/written (permission denied, read-only filesystem, etc.).
sqlite3* openIndexForWrite(const std::string& locationPath, bool& readonly, std::string& errOut) {
    readonly = false;
    fs::path vulcanDir = fs::path(locationPath) / kVulcanDirName;
    std::error_code ec;
    fs::create_directories(vulcanDir, ec);
    if (ec) {
        readonly = true;
        errOut = ec.message();
        return nullptr;
    }

    sqlite3* db = nullptr;
    fs::path dbPath = vulcanDir / kIndexDbName;
    int rc = sqlite3_open_v2(dbPath.string().c_str(), &db,
                              SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
    if (rc != SQLITE_OK) {
        readonly = (rc == SQLITE_READONLY || rc == SQLITE_CANTOPEN || rc == SQLITE_IOERR);
        errOut = db ? sqlite3_errmsg(db) : "failed to open index database";
        if (db) sqlite3_close(db);
        return nullptr;
    }
    return db;
}

} // namespace

UpdateIndexResult UpdateIndex(const std::string& locationPath) {
    UpdateIndexResult result;

    if (locationPath.empty()) {
        result.error_code = ERROR_CODE_INVALID_ARGUMENT;
        result.message     = "location_path is required";
        return result;
    }

    std::lock_guard<std::mutex> guard(lockFor(locationPath));

    bool readonly = false;
    std::string openErr;
    sqlite3* db = openIndexForWrite(locationPath, readonly, openErr);
    if (!db) {
        result.error_code = readonly ? ERROR_CODE_LOCATION_READONLY : ERROR_CODE_INTERNAL_ERROR;
        result.message     = openErr;
        spdlog::warn("[vulcan] UpdateIndex({}) failed to open index: {}", locationPath, openErr);
        return result;
    }

    std::string err;
    if (!ensureSchema(db, err)) {
        result.error_code = ERROR_CODE_INTERNAL_ERROR;
        result.message     = err;
        sqlite3_close(db);
        return result;
    }

    // Mark in-progress before the (potentially slow) walk so concurrent
    // Search calls can observe it via the previously-committed status.
    setMetaStatus(db, "in_progress", err);

    int32_t indexedCount = 0;
    bool walkFailed = false;
    std::string walkErr;

    execSql(db, "BEGIN IMMEDIATE TRANSACTION;", err);
    execSql(db, "DELETE FROM files;", err);

    static const char* kInsertSql =
        "INSERT INTO files(relative_path, parent_relative_path, name, name_lower, "
        "is_directory, size, modified_time, kind) VALUES (?1, ?2, ?3, ?4, ?5, ?6, ?7, ?8);";
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(db, kInsertSql, -1, &stmt, nullptr) != SQLITE_OK) {
        walkFailed = true;
        walkErr    = sqlite3_errmsg(db);
    }

    if (!walkFailed) {
        std::error_code ec;
        fs::recursive_directory_iterator it(
            locationPath, fs::directory_options::skip_permission_denied, ec);
        fs::recursive_directory_iterator end;
        for (; it != end && !ec; it.increment(ec)) {
            const fs::path& p = it->path();

            // Skip the .vulcan directory (and everything under it) — it must
            // never be indexed as if it were ordinary file-system content.
            fs::path rel = fs::relative(p, locationPath, ec);
            if (ec) continue;
            const std::string relStr = rel.generic_string();
            if (relStr == kVulcanDirName ||
                relStr.rfind(std::string(kVulcanDirName) + "/", 0) == 0) {
                if (it->is_directory(ec)) it.disable_recursion_pending();
                continue;
            }

            bool isDir = it->is_directory(ec);
            if (ec) continue;

            fs::path parentRel = rel.parent_path();
            std::string name = p.filename().string();
            std::string nameLower = toLower(name);

            int64_t size = 0;
            int64_t mtime = 0;
            if (!isDir) {
                std::error_code sizeEc;
                size = static_cast<int64_t>(fs::file_size(p, sizeEc));
                if (sizeEc) size = 0;
            }
            std::error_code timeEc;
            auto ftime = fs::last_write_time(p, timeEc);
            if (!timeEc) mtime = toUnixSeconds(ftime);

            std::string kind = kindForEntry(isDir, p);

            sqlite3_reset(stmt);
            sqlite3_bind_text(stmt, 1, relStr.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, parentRel.generic_string().c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, nameLower.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(stmt, 5, isDir ? 1 : 0);
            sqlite3_bind_int64(stmt, 6, size);
            sqlite3_bind_int64(stmt, 7, mtime);
            sqlite3_bind_text(stmt, 8, kind.c_str(), -1, SQLITE_TRANSIENT);

            if (sqlite3_step(stmt) == SQLITE_DONE) {
                ++indexedCount;
            }
        }
    }
    if (stmt) sqlite3_finalize(stmt);

    if (walkFailed) {
        execSql(db, "ROLLBACK;", err);
        setMetaStatus(db, "failed", err);
        result.error_code = ERROR_CODE_INTERNAL_ERROR;
        result.message     = walkErr;
        sqlite3_close(db);
        return result;
    }

    execSql(db, "COMMIT;", err);
    setMetaStatus(db, "ready", err);

    result.success             = true;
    result.error_code          = ERROR_CODE_OK;
    result.indexed_file_count  = indexedCount;
    spdlog::info("[vulcan] UpdateIndex({}) indexed {} entries", locationPath, indexedCount);

    sqlite3_close(db);
    return result;
}

} // namespace vulcan
