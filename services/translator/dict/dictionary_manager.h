#pragma once

#include "dict/dictionary_backend.h"

#include <memory>
#include <string>
#include <vector>

namespace translator {

/**
 * 管理多本本地词典（MDict .mdx / SQLite），支持容错加载与聚合查询。
 */
class DictionaryManager {
public:
  DictionaryManager() = default;

  void addDictionaryFile(const std::string &path);
  void addDictionaryDirectory(const std::string &dirPath);

  [[nodiscard]] std::vector<DictionaryInfo> dictionaries() const;
  [[nodiscard]] size_t loadedCount() const;
  [[nodiscard]] bool hasWord(const std::string &word) const;
  [[nodiscard]] std::vector<LookupEntry>
  lookupExact(const std::string &word) const;

private:
  std::vector<std::unique_ptr<IDictionaryBackend>> m_backends;
};

} // namespace translator
