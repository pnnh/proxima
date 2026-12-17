#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace translator {

struct ServerConfig {
  std::string host{"127.0.0.1"};
  uint16_t port{18900};
  std::vector<std::string> dictPaths;
  std::vector<std::string> dictDirs;
};

struct DictionaryInfo {
  std::string id;
  std::string name;
  std::string format; // "mdx" | "sqlite"
  std::string path;
  std::string status; // "loaded" | "error"
  std::string error;
};

struct LookupEntry {
  std::string headword;
  std::string phonetic;
  std::string definition;
  std::string dictionary;
};

struct LookupRequest {
  std::string word;
  std::string text;
  int cursorOffset{-1};
  bool hasCursor{false};
};

struct LookupResponse {
  bool found{false};
  std::string matchedWord;
  std::vector<LookupEntry> entries;
};

struct TranslateRequest {
  std::string text;
  std::string from{"auto"};
  std::string to{"auto"};
};

struct TranslateResponse {
  std::string status; // "ok" | "provider_unavailable"
  std::string provider;
  std::string translatedText;
  std::string message;
};

} // namespace translator
