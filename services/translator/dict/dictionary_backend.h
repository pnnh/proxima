#pragma once

#include "core/types.h"

#include <string>
#include <vector>

namespace translator {

/**
 * 统一词典后端接口，由 MDict (.mdx) 与 SQLite 等具体实现类继承。
 */
class IDictionaryBackend {
public:
  virtual ~IDictionaryBackend() = default;

  [[nodiscard]] virtual const DictionaryInfo &info() const = 0;
  virtual bool load() = 0;
  [[nodiscard]] virtual bool hasWord(const std::string &word) const = 0;
  [[nodiscard]] virtual std::vector<LookupEntry>
  lookupExact(const std::string &word) const = 0;
};

} // namespace translator
