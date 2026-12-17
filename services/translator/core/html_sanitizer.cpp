#include "core/html_sanitizer.h"

#include <algorithm>
#include <cctype>
#include <string>

namespace translator {
namespace {

std::string toLowerAscii(std::string_view s) {
  std::string out;
  out.reserve(s.size());
  for (unsigned char c : s) {
    out.push_back(static_cast<char>(std::tolower(c)));
  }
  return out;
}

bool isBlockBreakTag(const std::string &lowerTag) {
  return lowerTag == "br" || lowerTag == "br/" || lowerTag == "/p" ||
         lowerTag == "/div" || lowerTag == "/li" || lowerTag == "/tr" ||
         lowerTag == "/h1" || lowerTag == "/h2" || lowerTag == "/h3" ||
         lowerTag == "/h4" || lowerTag == "/h5" || lowerTag == "/h6" ||
         lowerTag == "hr" || lowerTag == "hr/";
}

void stripTagBlock(std::string &text, std::string_view openTag,
                   std::string_view closeTag) {
  for (;;) {
    const std::string lower = toLowerAscii(text);
    const size_t start = lower.find(openTag);
    if (start == std::string::npos) {
      break;
    }
    const size_t end = lower.find(closeTag, start + openTag.size());
    if (end == std::string::npos) {
      text.erase(start);
      break;
    }
    text.erase(start, end + closeTag.size() - start);
  }
}

std::string decodeEntities(std::string_view input) {
  std::string out;
  out.reserve(input.size());
  for (size_t i = 0; i < input.size(); ++i) {
    if (input[i] != '&') {
      out.push_back(input[i]);
      continue;
    }
    const size_t semi = input.find(';', i + 1);
    if (semi == std::string_view::npos || semi - i > 10) {
      out.push_back('&');
      continue;
    }
    const std::string_view ent = input.substr(i + 1, semi - i - 1);
    if (ent == "nbsp") {
      out.push_back(' ');
    } else if (ent == "amp") {
      out.push_back('&');
    } else if (ent == "lt") {
      out.push_back('<');
    } else if (ent == "gt") {
      out.push_back('>');
    } else if (ent == "quot") {
      out.push_back('"');
    } else if (ent == "apos" || ent == "#39") {
      out.push_back('\'');
    } else {
      out.append(input.substr(i, semi - i + 1));
    }
    i = semi;
  }
  return out;
}

} // namespace

std::string sanitizeHtml(std::string_view html) {
  std::string work(html);
  stripTagBlock(work, "<script", "</script>");
  stripTagBlock(work, "<style", "</style>");

  std::string stripped;
  stripped.reserve(work.size());
  for (size_t i = 0; i < work.size(); ++i) {
    if (work[i] != '<') {
      stripped.push_back(work[i]);
      continue;
    }
    const size_t close = work.find('>', i + 1);
    if (close == std::string::npos) {
      break;
    }
    std::string_view inner(work.data() + i + 1, close - i - 1);
    // 提取标签名（含可选前导 '/'）
    size_t pos = 0;
    while (pos < inner.size() &&
           std::isspace(static_cast<unsigned char>(inner[pos]))) {
      ++pos;
    }
    size_t endName = pos;
    while (endName < inner.size() &&
           !std::isspace(static_cast<unsigned char>(inner[endName]))) {
      ++endName;
    }
    const std::string tagName =
      toLowerAscii(inner.substr(pos, endName - pos));
    if (isBlockBreakTag(tagName)) {
      stripped.push_back('\n');
    } else if (tagName == "li") {
      stripped.append("• ");
    }
    i = close;
  }

  const std::string decoded = decodeEntities(stripped);

  // 合并多余连续空行与行首尾空白
  std::string result;
  result.reserve(decoded.size());
  int consecutiveNewlines = 0;
  bool atLineStart = true;
  for (char ch : decoded) {
    if (ch == '\r') {
      continue;
    }
    if (ch == '\n') {
      while (!result.empty() && result.back() == ' ') {
        result.pop_back();
      }
      if (!result.empty() && consecutiveNewlines < 2) {
        result.push_back('\n');
        ++consecutiveNewlines;
      }
      atLineStart = true;
      continue;
    }
    if (ch == ' ' || ch == '\t') {
      if (!atLineStart && !result.empty() && result.back() != ' ') {
        result.push_back(' ');
      }
      continue;
    }
    result.push_back(ch);
    consecutiveNewlines = 0;
    atLineStart = false;
  }

  while (!result.empty() &&
         (result.back() == '\n' || result.back() == ' ')) {
    result.pop_back();
  }
  return result;
}

} // namespace translator
