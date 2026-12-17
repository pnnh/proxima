#include "core/word_extractor.h"

#include <algorithm>
#include <cstdint>
#include <vector>

namespace translator {
namespace {

constexpr int kMaxCjkMatchLen = 12;

struct CodepointSpan {
  char32_t cp{0};
  size_t byteStart{0};
  size_t byteEnd{0};
};

std::vector<CodepointSpan> decodeUtf8(std::string_view s) {
  std::vector<CodepointSpan> out;
  out.reserve(s.size());
  size_t i = 0;
  while (i < s.size()) {
    const uint8_t b0 = static_cast<uint8_t>(s[i]);
    char32_t cp = 0;
    size_t len = 1;
    if ((b0 & 0x80) == 0) {
      cp = b0;
      len = 1;
    } else if ((b0 & 0xE0) == 0xC0 && i + 1 < s.size()) {
      cp = ((b0 & 0x1F) << 6) | (static_cast<uint8_t>(s[i + 1]) & 0x3F);
      len = 2;
    } else if ((b0 & 0xF0) == 0xE0 && i + 2 < s.size()) {
      cp = ((b0 & 0x0F) << 12) |
           ((static_cast<uint8_t>(s[i + 1]) & 0x3F) << 6) |
           (static_cast<uint8_t>(s[i + 2]) & 0x3F);
      len = 3;
    } else if ((b0 & 0xF8) == 0xF0 && i + 3 < s.size()) {
      cp = ((b0 & 0x07) << 18) |
           ((static_cast<uint8_t>(s[i + 1]) & 0x3F) << 12) |
           ((static_cast<uint8_t>(s[i + 2]) & 0x3F) << 6) |
           (static_cast<uint8_t>(s[i + 3]) & 0x3F);
      len = 4;
    } else {
      cp = 0xFFFD;
      len = 1;
    }
    out.push_back(CodepointSpan{cp, i, i + len});
    i += len;
  }
  return out;
}

bool isAsciiAlphaNum(char32_t cp) {
  return (cp >= 'a' && cp <= 'z') || (cp >= 'A' && cp <= 'Z') ||
         (cp >= '0' && cp <= '9');
}

bool isWordConnector(char32_t cp) { return cp == '\'' || cp == '-'; }

bool isCjkChar(char32_t cp) {
  return (cp >= 0x4E00 && cp <= 0x9FFF) || (cp >= 0x3400 && cp <= 0x4DBF) ||
         (cp >= 0xF900 && cp <= 0xFAFF) || (cp >= 0x20000 && cp <= 0x2A6DF);
}

} // namespace

std::optional<std::string>
extractWordAtCursor(std::string_view utf8Text, int cursorOffset,
                    const std::function<bool(const std::string &)> &hasWordFn,
                    std::string *errorOut) {
  if (utf8Text.empty()) {
    if (errorOut) {
      *errorOut = "text 不能为空";
    }
    return std::nullopt;
  }

  const auto spans = decodeUtf8(utf8Text);
  if (cursorOffset < 0 ||
      static_cast<size_t>(cursorOffset) >= spans.size()) {
    if (errorOut) {
      *errorOut = "cursorOffset 超出文本长度范围";
    }
    return std::nullopt;
  }

  const size_t idx = static_cast<size_t>(cursorOffset);
  const char32_t cur = spans[idx].cp;

  // 英文单词边界提取（含内部 ' 与 -）
  if (isAsciiAlphaNum(cur) ||
      (isWordConnector(cur) && idx > 0 && idx + 1 < spans.size() &&
       isAsciiAlphaNum(spans[idx - 1].cp) &&
       isAsciiAlphaNum(spans[idx + 1].cp))) {
    size_t left = idx;
    while (left > 0 && (isAsciiAlphaNum(spans[left - 1].cp) ||
                        isWordConnector(spans[left - 1].cp))) {
      --left;
    }
    size_t right = idx;
    while (right + 1 < spans.size() &&
           (isAsciiAlphaNum(spans[right + 1].cp) ||
            isWordConnector(spans[right + 1].cp))) {
      ++right;
    }
    while (left < right && isWordConnector(spans[left].cp)) {
      ++left;
    }
    while (right > left && isWordConnector(spans[right].cp)) {
      --right;
    }
    return std::string(utf8Text.substr(
      spans[left].byteStart, spans[right].byteEnd - spans[left].byteStart));
  }

  // 中文最大匹配（覆盖光标位置的最长词条）
  if (isCjkChar(cur)) {
    size_t cjkLeft = idx;
    while (cjkLeft > 0 && (idx - cjkLeft) < static_cast<size_t>(kMaxCjkMatchLen - 1) &&
           isCjkChar(spans[cjkLeft - 1].cp)) {
      --cjkLeft;
    }
    size_t cjkRight = idx;
    while (cjkRight + 1 < spans.size() &&
           (cjkRight - idx) < static_cast<size_t>(kMaxCjkMatchLen - 1) &&
           isCjkChar(spans[cjkRight + 1].cp)) {
      ++cjkRight;
    }

    const int maxLen = std::min(
      kMaxCjkMatchLen, static_cast<int>(cjkRight - cjkLeft + 1));
    for (int len = maxLen; len >= 2; --len) {
      const size_t minStart =
        std::max(cjkLeft, idx >= static_cast<size_t>(len - 1)
                            ? idx - static_cast<size_t>(len - 1)
                            : 0);
      const size_t maxStart =
        std::min(idx, cjkRight + 1 - static_cast<size_t>(len));
      for (size_t s = minStart; s <= maxStart; ++s) {
        const size_t e = s + static_cast<size_t>(len) - 1;
        std::string candidate(utf8Text.substr(
          spans[s].byteStart, spans[e].byteEnd - spans[s].byteStart));
        if (hasWordFn && hasWordFn(candidate)) {
          return candidate;
        }
      }
    }
    return std::string(
      utf8Text.substr(spans[idx].byteStart, spans[idx].byteEnd - spans[idx].byteStart));
  }

  return std::string{};
}

} // namespace translator
