#include "dict/sqlite/sqlite_dictionary.h"

#include <filesystem>
#include <sqlite3.h>

namespace translator {

SqliteDictionary::SqliteDictionary(std::string id, std::string path) {
  m_info.id = std::move(id);
  m_info.path = std::move(path);
  m_info.format = "sqlite";
  m_info.name = std::filesystem::path(m_info.path).stem().string();
  m_info.status = "error";
}

SqliteDictionary::~SqliteDictionary() {
  std::lock_guard<std::mutex> lock(m_mutex);
  if (m_db) {
    sqlite3_close(m_db);
    m_db = nullptr;
  }
}

const DictionaryInfo &SqliteDictionary::info() const { return m_info; }

bool SqliteDictionary::load() {
  std::lock_guard<std::mutex> lock(m_mutex);
  if (m_db) {
    sqlite3_close(m_db);
    m_db = nullptr;
  }

  std::error_code ec;
  if (!std::filesystem::exists(m_info.path, ec) ||
      !std::filesystem::is_regular_file(m_info.path, ec)) {
    m_info.status = "error";
    m_info.error = "词典文件不存在或不可读";
    return false;
  }

  const int rc = sqlite3_open_v2(m_info.path.c_str(), &m_db,
                                 SQLITE_OPEN_READONLY | SQLITE_OPEN_NOMUTEX,
                                 nullptr);
  if (rc != SQLITE_OK || !m_db) {
    m_info.status = "error";
    m_info.error = m_db ? sqlite3_errmsg(m_db) : "无法打开 SQLite 数据库";
    if (m_db) {
      sqlite3_close(m_db);
      m_db = nullptr;
    }
    return false;
  }

  const char *checkSql =
    "SELECT 1 FROM sqlite_master WHERE type='table' AND name='stardict' LIMIT 1";
  sqlite3_stmt *stmt = nullptr;
  if (sqlite3_prepare_v2(m_db, checkSql, -1, &stmt, nullptr) != SQLITE_OK) {
    m_info.status = "error";
    m_info.error = sqlite3_errmsg(m_db);
    sqlite3_close(m_db);
    m_db = nullptr;
    return false;
  }
  const int stepRc = sqlite3_step(stmt);
  sqlite3_finalize(stmt);
  if (stepRc != SQLITE_ROW) {
    m_info.status = "error";
    m_info.error = "缺少 stardict 词典表";
    sqlite3_close(m_db);
    m_db = nullptr;
    return false;
  }

  m_info.status = "loaded";
  m_info.error.clear();
  return true;
}

bool SqliteDictionary::hasWord(const std::string &word) const {
  if (word.empty()) {
    return false;
  }
  std::lock_guard<std::mutex> lock(m_mutex);
  if (!m_db) {
    return false;
  }

  const char *sql =
    "SELECT 1 FROM stardict WHERE word = ? COLLATE NOCASE LIMIT 1";
  sqlite3_stmt *stmt = nullptr;
  if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return false;
  }
  sqlite3_bind_text(stmt, 1, word.data(), static_cast<int>(word.size()),
                    SQLITE_TRANSIENT);
  const bool found = (sqlite3_step(stmt) == SQLITE_ROW);
  sqlite3_finalize(stmt);
  return found;
}

std::vector<LookupEntry>
SqliteDictionary::lookupExact(const std::string &word) const {
  std::vector<LookupEntry> entries;
  if (word.empty()) {
    return entries;
  }
  std::lock_guard<std::mutex> lock(m_mutex);
  if (!m_db) {
    return entries;
  }

  const char *sql =
    "SELECT word, COALESCE(phonetic, ''), COALESCE(definition, ''), "
    "COALESCE(translation, '') FROM stardict WHERE word = ? COLLATE NOCASE LIMIT 16";
  sqlite3_stmt *stmt = nullptr;
  if (sqlite3_prepare_v2(m_db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
    return entries;
  }
  sqlite3_bind_text(stmt, 1, word.data(), static_cast<int>(word.size()),
                    SQLITE_TRANSIENT);

  while (sqlite3_step(stmt) == SQLITE_ROW) {
    auto colStr = [stmt](int col) -> std::string {
      const auto *txt = sqlite3_column_text(stmt, col);
      const int bytes = sqlite3_column_bytes(stmt, col);
      return txt ? std::string(reinterpret_cast<const char *>(txt),
                               static_cast<size_t>(bytes))
                 : std::string();
    };

    LookupEntry entry;
    entry.headword = colStr(0);
    entry.phonetic = colStr(1);
    const std::string engDef = colStr(2);
    const std::string zhTrans = colStr(3);
    if (!zhTrans.empty() && !engDef.empty()) {
      entry.definition = zhTrans + "\n" + engDef;
    } else if (!zhTrans.empty()) {
      entry.definition = zhTrans;
    } else {
      entry.definition = engDef;
    }
    entry.dictionary = m_info.name;
    entries.push_back(std::move(entry));
  }

  sqlite3_finalize(stmt);
  return entries;
}

} // namespace translator
