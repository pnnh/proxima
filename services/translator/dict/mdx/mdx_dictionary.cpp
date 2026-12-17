#include "dict/mdx/mdx_dictionary.h"

#include "core/html_sanitizer.h"
#include "dict/mdx/ripemd128.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <zlib.h>

namespace translator {
namespace {

constexpr uint64_t kMaxAllocBytes = 256ULL * 1024ULL * 1024ULL;
constexpr int kMaxLinkDepth = 8;

std::string toLowerAscii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) {
    out.push_back(static_cast<char>(std::tolower(c)));
  }
  return out;
}

std::string trimAscii(std::string_view s) {
  size_t b = 0;
  size_t e = s.size();
  while (b < e && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n'))
    ++b;
  while (e > b &&
         (s[e - 1] == ' ' || s[e - 1] == '\t' || s[e - 1] == '\r' ||
          s[e - 1] == '\n'))
    --e;
  return std::string(s.substr(b, e - b));
}

uint32_t readBE32(const uint8_t *p) {
  return (static_cast<uint32_t>(p[0]) << 24) |
         (static_cast<uint32_t>(p[1]) << 16) |
         (static_cast<uint32_t>(p[2]) << 8) | static_cast<uint32_t>(p[3]);
}

uint64_t readBE64(const uint8_t *p) {
  return (static_cast<uint64_t>(readBE32(p)) << 32) |
         static_cast<uint64_t>(readBE32(p + 4));
}

uint64_t readNumber(const uint8_t *p, int width) {
  return width == 8 ? readBE64(p) : static_cast<uint64_t>(readBE32(p));
}

void appendUtf8(std::string &out, uint32_t cp) {
  if (cp <= 0x7F) {
    out.push_back(static_cast<char>(cp));
  } else if (cp <= 0x7FF) {
    out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp <= 0xFFFF) {
    out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  } else if (cp <= 0x10FFFF) {
    out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
    out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
  }
}

std::string utf16LeToUtf8(const uint8_t *data, size_t byteLen) {
  std::string out;
  out.reserve(byteLen);
  for (size_t i = 0; i + 1 < byteLen; i += 2) {
    const uint16_t u1 = static_cast<uint16_t>(data[i]) |
                        (static_cast<uint16_t>(data[i + 1]) << 8);
    if (u1 >= 0xD800 && u1 <= 0xDBFF && i + 3 < byteLen) {
      const uint16_t u2 = static_cast<uint16_t>(data[i + 2]) |
                          (static_cast<uint16_t>(data[i + 3]) << 8);
      if (u2 >= 0xDC00 && u2 <= 0xDFFF) {
        const uint32_t cp =
          0x10000U + ((static_cast<uint32_t>(u1 - 0xD800) << 10) |
                      static_cast<uint32_t>(u2 - 0xDC00));
        appendUtf8(out, cp);
        i += 2;
        continue;
      }
    }
    appendUtf8(out, u1);
  }
  return out;
}

std::string extractXmlAttr(const std::string &xml, const std::string &attr) {
  const std::string needle = attr + "=\"";
  size_t pos = xml.find(needle);
  if (pos == std::string::npos) {
    return {};
  }
  pos += needle.size();
  const size_t end = xml.find('"', pos);
  if (end == std::string::npos) {
    return {};
  }
  return xml.substr(pos, end - pos);
}

void fastDecrypt(uint8_t *data, size_t len, const uint8_t *key, size_t keyLen) {
  uint8_t previous = 0x36;
  for (size_t i = 0; i < len; ++i) {
    uint8_t t = static_cast<uint8_t>((data[i] >> 4) | (data[i] << 4));
    t = t ^ previous ^ static_cast<uint8_t>(i & 0xFF) ^ key[i % keyLen];
    previous = data[i];
    data[i] = t;
  }
}

bool decompressBlock(const uint8_t *src, size_t srcLen, uint64_t expectedSize,
                     std::vector<uint8_t> &dst, std::string &errOut) {
  if (srcLen < 8) {
    errOut = "MDict 压缩块长度不足";
    return false;
  }
  if (expectedSize > kMaxAllocBytes) {
    errOut = "MDict 块解压目标尺寸异常过大";
    return false;
  }
  const uint8_t compType = src[0];
  const uint8_t *payload = src + 8;
  const size_t payloadLen = srcLen - 8;

  if (compType == 0x00) {
    dst.assign(payload, payload + payloadLen);
    return true;
  }
  if (compType == 0x01) {
    errOut = "暂不支持 LZO 压缩的 MDict 词典";
    return false;
  }
  if (compType != 0x02) {
    errOut = "未知的 MDict 块压缩格式";
    return false;
  }

  dst.resize(static_cast<size_t>(expectedSize));
  uLongf destLen = static_cast<uLongf>(dst.size());
  const int rc = uncompress(dst.data(), &destLen, payload,
                            static_cast<uLong>(payloadLen));
  if (rc != Z_OK) {
    errOut = "zlib 解压 MDict 数据块失败";
    return false;
  }
  dst.resize(static_cast<size_t>(destLen));
  return true;
}

} // namespace

MdxDictionary::MdxDictionary(std::string id, std::string path) {
  m_info.id = std::move(id);
  m_info.path = std::move(path);
  m_info.format = "mdx";
  m_info.name = std::filesystem::path(m_info.path).stem().string();
  m_info.status = "error";
}

const DictionaryInfo &MdxDictionary::info() const { return m_info; }

bool MdxDictionary::failLoad(const std::string &reason) {
  m_info.status = "error";
  m_info.error = reason;
  m_entries.clear();
  m_index.clear();
  m_recordBlocks.clear();
  if (m_file.is_open()) {
    m_file.close();
  }
  return false;
}

bool MdxDictionary::load() {
  std::lock_guard<std::mutex> lock(m_fileMutex);
  m_entries.clear();
  m_index.clear();
  m_recordBlocks.clear();
  m_totalRecordDecompSize = 0;

  std::error_code ec;
  if (!std::filesystem::exists(m_info.path, ec) ||
      !std::filesystem::is_regular_file(m_info.path, ec)) {
    return failLoad("词典文件不存在或不可读");
  }
  const uint64_t fileSize = std::filesystem::file_size(m_info.path, ec);
  if (ec || fileSize < 16) {
    return failLoad("无效的 MDict 文件大小");
  }

  m_file.open(m_info.path, std::ios::binary);
  if (!m_file.is_open()) {
    return failLoad("无法打开 MDict 文件");
  }

  auto readExact = [&](uint8_t *buf, size_t n) -> bool {
    m_file.read(reinterpret_cast<char *>(buf), static_cast<std::streamsize>(n));
    return m_file.good() &&
           static_cast<size_t>(m_file.gcount()) == n;
  };

  uint8_t lenBuf[4]{};
  if (!readExact(lenBuf, 4)) {
    return failLoad("无法读取 MDict 头部长度");
  }
  const uint32_t headerBytesSize = readBE32(lenBuf);
  if (headerBytesSize == 0 || headerBytesSize > 4 * 1024 * 1024 ||
      4ULL + headerBytesSize + 4ULL > fileSize) {
    return failLoad("无效的 MDict 文件头");
  }

  std::vector<uint8_t> headerRaw(headerBytesSize);
  if (!readExact(headerRaw.data(), headerBytesSize)) {
    return failLoad("读取 MDict 文件头失败");
  }
  uint8_t adlerBuf[4]{};
  if (!readExact(adlerBuf, 4)) {
    return failLoad("读取 MDict 头部校验和失败");
  }

  const std::string headerXml = utf16LeToUtf8(headerRaw.data(), headerBytesSize);
  const std::string verStr = extractXmlAttr(headerXml, "GeneratedByEngineVersion");
  double ver = 2.0;
  if (!verStr.empty()) {
    try {
      ver = std::stod(verStr);
    } catch (...) {
      ver = 2.0;
    }
  }
  m_version = (ver < 2.0) ? 1 : 2;
  const int numWidth = (m_version >= 2) ? 8 : 4;

  const std::string encStr = toLowerAscii(extractXmlAttr(headerXml, "Encoding"));
  m_utf16 = (encStr == "utf-16" || encStr == "utf16");

  const std::string encAttr = extractXmlAttr(headerXml, "Encrypted");
  m_encrypted = 0;
  if (!encAttr.empty()) {
    if (encAttr == "Yes" || encAttr == "yes") {
      m_encrypted = 1;
    } else if (encAttr != "No" && encAttr != "no") {
      try {
        m_encrypted = std::stoi(encAttr);
      } catch (...) {
        m_encrypted = 0;
      }
    }
  }
  if ((m_encrypted & 0x01) != 0) {
    return failLoad("暂不支持用户密钥加密（Encrypted=1）的 MDict 词典");
  }

  const std::string title = trimAscii(extractXmlAttr(headerXml, "Title"));
  if (!title.empty() && title != "Title (No HTML code allowed)") {
    m_info.name = title;
  }

  // 读取 keyword section header
  const size_t keyHeaderSize = (m_version >= 2) ? 40 : 16;
  std::vector<uint8_t> keyHeader(keyHeaderSize);
  if (!readExact(keyHeader.data(), keyHeaderSize)) {
    return failLoad("读取 MDict 关键词头失败");
  }
  if (m_version >= 2) {
    if (!readExact(adlerBuf, 4)) {
      return failLoad("读取 MDict 关键词头校验和失败");
    }
  }

  const uint64_t numKeyBlocks = readNumber(keyHeader.data(), numWidth);
  const uint64_t numEntries = readNumber(keyHeader.data() + numWidth, numWidth);
  const uint64_t keyBlockInfoDecompSize =
    (m_version >= 2) ? readNumber(keyHeader.data() + numWidth * 2, numWidth) : 0;
  const uint64_t keyBlockInfoSize =
    readNumber(keyHeader.data() + numWidth * (m_version >= 2 ? 3 : 2), numWidth);
  const uint64_t keyBlockSize =
    readNumber(keyHeader.data() + numWidth * (m_version >= 2 ? 4 : 3), numWidth);

  if (keyBlockInfoSize == 0 || keyBlockInfoSize > kMaxAllocBytes ||
      keyBlockSize > kMaxAllocBytes || numKeyBlocks > 1000000ULL) {
    return failLoad("MDict 关键词索引尺寸异常");
  }

  // 读取并解析 key_block_info
  std::vector<uint8_t> keyBlockInfoRaw(static_cast<size_t>(keyBlockInfoSize));
  if (!readExact(keyBlockInfoRaw.data(), static_cast<size_t>(keyBlockInfoSize))) {
    return failLoad("读取 MDict 关键词索引信息失败");
  }

  std::vector<uint8_t> keyBlockInfo;
  std::string errMsg;
  if (m_version >= 2) {
    if (keyBlockInfoRaw.size() < 8) {
      return failLoad("MDict v2 关键词索引块无效");
    }
    if ((m_encrypted & 0x02) != 0) {
      uint8_t seed[8]{};
      std::memcpy(seed, keyBlockInfoRaw.data() + 4, 4);
      seed[4] = 0x95;
      seed[5] = 0x36;
      seed[6] = 0x00;
      seed[7] = 0x00;
      const auto digest = ripemd128(seed, sizeof(seed));
      fastDecrypt(keyBlockInfoRaw.data() + 8, keyBlockInfoRaw.size() - 8,
                  digest.data(), digest.size());
    }
    if (!decompressBlock(keyBlockInfoRaw.data(), keyBlockInfoRaw.size(),
                         keyBlockInfoDecompSize, keyBlockInfo, errMsg)) {
      return failLoad(errMsg);
    }
  } else {
    keyBlockInfo = std::move(keyBlockInfoRaw);
  }

  struct KeyBlockMeta {
    uint64_t compSize{0};
    uint64_t decompSize{0};
  };
  std::vector<KeyBlockMeta> keyBlockMetas;
  keyBlockMetas.reserve(static_cast<size_t>(numKeyBlocks));

  size_t off = 0;
  for (uint64_t i = 0; i < numKeyBlocks; ++i) {
    if (off + static_cast<size_t>(numWidth) > keyBlockInfo.size()) {
      return failLoad("MDict 关键词索引条目越界");
    }
    off += static_cast<size_t>(numWidth); // num_entries in block

    const size_t textSizeWidth = (m_version >= 2) ? 2 : 1;
    if (off + textSizeWidth > keyBlockInfo.size()) {
      return failLoad("MDict 关键词首词长度越界");
    }
    uint64_t firstLen = (textSizeWidth == 2)
                          ? ((static_cast<uint64_t>(keyBlockInfo[off]) << 8) |
                             keyBlockInfo[off + 1])
                          : keyBlockInfo[off];
    off += textSizeWidth;
    const size_t firstBytes =
      static_cast<size_t>(firstLen + (m_version >= 2 ? 1 : 0)) *
      (m_utf16 ? 2 : 1);
    if (off + firstBytes + textSizeWidth > keyBlockInfo.size()) {
      return failLoad("MDict 关键词首词数据越界");
    }
    off += firstBytes;

    uint64_t lastLen = (textSizeWidth == 2)
                         ? ((static_cast<uint64_t>(keyBlockInfo[off]) << 8) |
                            keyBlockInfo[off + 1])
                         : keyBlockInfo[off];
    off += textSizeWidth;
    const size_t lastBytes =
      static_cast<size_t>(lastLen + (m_version >= 2 ? 1 : 0)) *
      (m_utf16 ? 2 : 1);
    if (off + lastBytes + static_cast<size_t>(numWidth) * 2 >
        keyBlockInfo.size()) {
      return failLoad("MDict 关键词尾词数据越界");
    }
    off += lastBytes;

    KeyBlockMeta meta;
    meta.compSize = readNumber(keyBlockInfo.data() + off, numWidth);
    off += static_cast<size_t>(numWidth);
    meta.decompSize = readNumber(keyBlockInfo.data() + off, numWidth);
    off += static_cast<size_t>(numWidth);
    keyBlockMetas.push_back(meta);
  }

  // 读取并解压所有 key blocks，建立词头偏移表
  std::vector<uint8_t> keyBlocksRaw(static_cast<size_t>(keyBlockSize));
  if (!readExact(keyBlocksRaw.data(), static_cast<size_t>(keyBlockSize))) {
    return failLoad("读取 MDict 关键词数据区失败");
  }

  m_entries.reserve(static_cast<size_t>(numEntries));
  size_t rawCursor = 0;
  for (const auto &meta : keyBlockMetas) {
    if (rawCursor + meta.compSize > keyBlocksRaw.size()) {
      return failLoad("MDict 关键词块大小超出数据区");
    }
    std::vector<uint8_t> block;
    if (!decompressBlock(keyBlocksRaw.data() + rawCursor,
                         static_cast<size_t>(meta.compSize), meta.decompSize,
                         block, errMsg)) {
      return failLoad(errMsg);
    }
    rawCursor += static_cast<size_t>(meta.compSize);

    size_t k = 0;
    const size_t termWidth = m_utf16 ? 2 : 1;
    while (k + static_cast<size_t>(numWidth) <= block.size()) {
      const uint64_t recOffset = readNumber(block.data() + k, numWidth);
      k += static_cast<size_t>(numWidth);
      size_t strEnd = k;
      if (m_utf16) {
        while (strEnd + 1 < block.size() &&
               (block[strEnd] != 0 || block[strEnd + 1] != 0)) {
          strEnd += 2;
        }
      } else {
        while (strEnd < block.size() && block[strEnd] != 0) {
          ++strEnd;
        }
      }
      if (strEnd + termWidth > block.size()) {
        break;
      }
      std::string headword =
        m_utf16 ? utf16LeToUtf8(block.data() + k, strEnd - k)
                : std::string(reinterpret_cast<const char *>(block.data() + k),
                              strEnd - k);
      k = strEnd + termWidth;

      if (!headword.empty()) {
        const size_t entryIdx = m_entries.size();
        m_index[toLowerAscii(headword)].push_back(entryIdx);
        m_entries.push_back(KeyEntry{recOffset, 0, std::move(headword)});
      }
    }
  }

  // 读取 record section header
  const size_t recHeaderSize = static_cast<size_t>(numWidth) * 4;
  std::vector<uint8_t> recHeader(recHeaderSize);
  if (!readExact(recHeader.data(), recHeaderSize)) {
    return failLoad("读取 MDict 正文索引头失败");
  }
  const uint64_t numRecordBlocks = readNumber(recHeader.data(), numWidth);
  const uint64_t recBlockInfoSize =
    readNumber(recHeader.data() + numWidth * 2, numWidth);
  if (recBlockInfoSize > kMaxAllocBytes || numRecordBlocks > 2000000ULL) {
    return failLoad("MDict 正文索引尺寸异常");
  }

  std::vector<uint8_t> recBlockInfo(static_cast<size_t>(recBlockInfoSize));
  if (!readExact(recBlockInfo.data(), static_cast<size_t>(recBlockInfoSize))) {
    return failLoad("读取 MDict 正文索引表失败");
  }

  uint64_t curFileOffset =
    static_cast<uint64_t>(m_file.tellg());
  uint64_t curDecompOffset = 0;
  m_recordBlocks.reserve(static_cast<size_t>(numRecordBlocks));

  size_t rOff = 0;
  for (uint64_t i = 0; i < numRecordBlocks; ++i) {
    if (rOff + static_cast<size_t>(numWidth) * 2 > recBlockInfo.size()) {
      return failLoad("MDict 正文块信息越界");
    }
    const uint64_t compSize = readNumber(recBlockInfo.data() + rOff, numWidth);
    rOff += static_cast<size_t>(numWidth);
    const uint64_t decompSize = readNumber(recBlockInfo.data() + rOff, numWidth);
    rOff += static_cast<size_t>(numWidth);

    m_recordBlocks.push_back(
      RecordBlockInfo{curFileOffset, compSize, curDecompOffset, decompSize});
    curFileOffset += compSize;
    curDecompOffset += decompSize;
  }
  m_totalRecordDecompSize = curDecompOffset;

  // 按文件逻辑顺序排序条目以计算每条记录的结束偏移
  std::vector<size_t> order(m_entries.size());
  for (size_t i = 0; i < order.size(); ++i) {
    order[i] = i;
  }
  std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
    return m_entries[a].recordOffset < m_entries[b].recordOffset;
  });
  for (size_t i = 0; i < order.size(); ++i) {
    const size_t idx = order[i];
    if (i + 1 < order.size()) {
      m_entries[idx].recordEnd = m_entries[order[i + 1]].recordOffset;
    } else {
      m_entries[idx].recordEnd = m_totalRecordDecompSize;
    }
  }

  m_info.status = "loaded";
  m_info.error.clear();
  return true;
}

bool MdxDictionary::readRecordBytes(uint64_t startOffset, uint64_t endOffset,
                                    std::string &outRaw) const {
  if (startOffset >= endOffset || endOffset > m_totalRecordDecompSize ||
      m_recordBlocks.empty()) {
    return false;
  }

  auto it = std::upper_bound(
    m_recordBlocks.begin(), m_recordBlocks.end(), startOffset,
    [](uint64_t val, const RecordBlockInfo &blk) {
      return val < blk.decompOffset + blk.decompSize;
    });
  if (it == m_recordBlocks.end()) {
    return false;
  }

  std::vector<uint8_t> assembled;
  assembled.reserve(static_cast<size_t>(endOffset - startOffset));

  std::lock_guard<std::mutex> lock(m_fileMutex);
  for (; it != m_recordBlocks.end() && it->decompOffset < endOffset; ++it) {
    std::vector<uint8_t> comp(static_cast<size_t>(it->compSize));
    m_file.clear();
    m_file.seekg(static_cast<std::streamoff>(it->fileOffset), std::ios::beg);
    m_file.read(reinterpret_cast<char *>(comp.data()),
                static_cast<std::streamsize>(comp.size()));
    if (!m_file.good()) {
      return false;
    }

    std::vector<uint8_t> decomp;
    std::string errMsg;
    if (!decompressBlock(comp.data(), comp.size(), it->decompSize, decomp,
                         errMsg)) {
      return false;
    }

    const uint64_t localStart =
      startOffset > it->decompOffset ? (startOffset - it->decompOffset) : 0;
    const uint64_t localEnd =
      std::min<uint64_t>(endOffset - it->decompOffset, decomp.size());
    if (localStart < localEnd) {
      assembled.insert(assembled.end(),
                       decomp.begin() + static_cast<ptrdiff_t>(localStart),
                       decomp.begin() + static_cast<ptrdiff_t>(localEnd));
    }
  }

  // 去除末尾可能存在的空终止符
  if (m_utf16) {
    while (assembled.size() >= 2 && assembled[assembled.size() - 1] == 0 &&
           assembled[assembled.size() - 2] == 0) {
      assembled.pop_back();
      assembled.pop_back();
    }
    outRaw = utf16LeToUtf8(assembled.data(), assembled.size());
  } else {
    while (!assembled.empty() && assembled.back() == 0) {
      assembled.pop_back();
    }
    outRaw.assign(reinterpret_cast<const char *>(assembled.data()),
                  assembled.size());
  }
  return true;
}

bool MdxDictionary::hasWord(const std::string &word) const {
  if (word.empty() || m_info.status != "loaded") {
    return false;
  }
  return m_index.find(toLowerAscii(word)) != m_index.end();
}

void MdxDictionary::lookupInternal(const std::string &word, int depth,
                                   std::vector<std::string> &visitedLower,
                                   std::vector<LookupEntry> &out) const {
  if (depth > kMaxLinkDepth) {
    return;
  }
  const std::string lower = toLowerAscii(word);
  if (std::find(visitedLower.begin(), visitedLower.end(), lower) !=
      visitedLower.end()) {
    return;
  }
  visitedLower.push_back(lower);

  const auto it = m_index.find(lower);
  if (it == m_index.end()) {
    return;
  }

  for (size_t idx : it->second) {
    const auto &ke = m_entries[idx];
    std::string rawHtml;
    if (!readRecordBytes(ke.recordOffset, ke.recordEnd, rawHtml)) {
      continue;
    }

    const std::string trimmed = trimAscii(rawHtml);
    constexpr std::string_view kLinkPrefix = "@@@LINK=";
    if (trimmed.rfind(kLinkPrefix, 0) == 0) {
      const std::string target = trimAscii(trimmed.substr(kLinkPrefix.size()));
      if (!target.empty()) {
        lookupInternal(target, depth + 1, visitedLower, out);
      }
      continue;
    }

    LookupEntry entry;
    entry.headword = ke.headword;
    entry.definition = sanitizeHtml(rawHtml);
    entry.dictionary = m_info.name;
    out.push_back(std::move(entry));
  }
}

std::vector<LookupEntry>
MdxDictionary::lookupExact(const std::string &word) const {
  std::vector<LookupEntry> out;
  if (word.empty() || m_info.status != "loaded") {
    return out;
  }
  std::vector<std::string> visited;
  lookupInternal(word, 0, visited, out);
  return out;
}

} // namespace translator
