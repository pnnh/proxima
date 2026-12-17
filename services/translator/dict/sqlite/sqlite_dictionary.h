#pragma once

#include "dict/dictionary_backend.h"

#include <mutex>
#include <string>

struct sqlite3;

namespace translator {

/**
 * SQLite（ECDICT 兼容 stardict 表）只读词典后端。
 */
class SqliteDictionary : public IDictionaryBackend {
public:
  SqliteDictionary(std::string id, std::string path);
  ~SqliteDictionary() override;

  SqliteDictionary(const SqliteDictionary &) = delete;
  SqliteDictionary &operator=(const SqliteDictionary &) = delete;

  [[nodiscard]] const DictionaryInfo &info() const override;
  bool load() override;
  [[nodiscard]] bool hasWord(const std::string &word) const override;
  [[nodiscard]] std::vector<LookupEntry>
  lookupExact(const std::string &word) const override;

private:
  DictionaryInfo m_info;
  mutable std::mutex m_mutex;
  sqlite3 *m_db{nullptr};
};

} // namespace translator
