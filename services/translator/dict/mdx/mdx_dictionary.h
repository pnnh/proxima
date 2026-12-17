#pragma once

#include "dict/dictionary_backend.h"

#include <cstdint>
#include <fstream>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

namespace translator {

/**
 * MDict (.mdx) v1.2/v2.0 词典后端：支持 UTF-8/UTF-16、zlib 压缩、
 * v2.0 索引解密、按需 record block 解压、@LINK= 防循环重定向与 HTML 清洗。
 */
class MdxDictionary : public IDictionaryBackend {
public:
  MdxDictionary(std::string id, std::string path);
  ~MdxDictionary() override = default;

  MdxDictionary(const MdxDictionary &) = delete;
  MdxDictionary &operator=(const MdxDictionary &) = delete;

  [[nodiscard]] const DictionaryInfo &info() const override;
  bool load() override;
  [[nodiscard]] bool hasWord(const std::string &word) const override;
  [[nodiscard]] std::vector<LookupEntry>
  lookupExact(const std::string &word) const override;

private:
  struct KeyEntry {
    uint64_t recordOffset{0};
    uint64_t recordEnd{0};
    std::string headword;
  };

  struct RecordBlockInfo {
    uint64_t fileOffset{0};
    uint64_t compSize{0};
    uint64_t decompOffset{0};
    uint64_t decompSize{0};
  };

  bool failLoad(const std::string &reason);
  [[nodiscard]] bool readRecordBytes(uint64_t startOffset, uint64_t endOffset,
                                     std::string &outRaw) const;
  void lookupInternal(const std::string &word, int depth,
                      std::vector<std::string> &visitedLower,
                      std::vector<LookupEntry> &out) const;

  DictionaryInfo m_info;
  mutable std::mutex m_fileMutex;
  mutable std::ifstream m_file;

  int m_version{2};
  bool m_utf16{false};
  int m_encrypted{0};
  std::vector<KeyEntry> m_entries;
  std::unordered_map<std::string, std::vector<size_t>> m_index;
  std::vector<RecordBlockInfo> m_recordBlocks;
  uint64_t m_totalRecordDecompSize{0};
};

} // namespace translator
