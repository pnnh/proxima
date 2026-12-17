#include "dict/dictionary_manager.h"

#include "dict/mdx/mdx_dictionary.h"
#include "dict/sqlite/sqlite_dictionary.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace translator {
namespace {

std::string toLowerAscii(std::string s) {
  for (char &c : s) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return s;
}

bool isSupportedExt(const std::string &lowerExt) {
  return lowerExt == ".mdx" || lowerExt == ".db" || lowerExt == ".sqlite" ||
         lowerExt == ".sqlite3";
}

} // namespace

void DictionaryManager::addDictionaryFile(const std::string &path) {
  const std::string id = "dict-" + std::to_string(m_backends.size());
  const std::string ext =
    toLowerAscii(std::filesystem::path(path).extension().string());

  std::unique_ptr<IDictionaryBackend> backend;
  if (ext == ".mdx") {
    backend = std::make_unique<MdxDictionary>(id, path);
  } else if (ext == ".db" || ext == ".sqlite" || ext == ".sqlite3") {
    backend = std::make_unique<SqliteDictionary>(id, path);
  } else {
    return;
  }

  backend->load();
  m_backends.push_back(std::move(backend));
}

void DictionaryManager::addDictionaryDirectory(const std::string &dirPath) {
  std::error_code ec;
  if (!std::filesystem::exists(dirPath, ec) ||
      !std::filesystem::is_directory(dirPath, ec)) {
    return;
  }

  std::vector<std::string> files;
  for (const auto &entry : std::filesystem::directory_iterator(dirPath, ec)) {
    if (!entry.is_regular_file(ec)) {
      continue;
    }
    const std::string ext =
      toLowerAscii(entry.path().extension().string());
    if (isSupportedExt(ext)) {
      files.push_back(entry.path().string());
    }
  }
  std::sort(files.begin(), files.end());
  for (const auto &file : files) {
    addDictionaryFile(file);
  }
}

std::vector<DictionaryInfo> DictionaryManager::dictionaries() const {
  std::vector<DictionaryInfo> list;
  list.reserve(m_backends.size());
  for (const auto &b : m_backends) {
    list.push_back(b->info());
  }
  return list;
}

size_t DictionaryManager::loadedCount() const {
  size_t count = 0;
  for (const auto &b : m_backends) {
    if (b->info().status == "loaded") {
      ++count;
    }
  }
  return count;
}

bool DictionaryManager::hasWord(const std::string &word) const {
  for (const auto &b : m_backends) {
    if (b->info().status == "loaded" && b->hasWord(word)) {
      return true;
    }
  }
  return false;
}

std::vector<LookupEntry>
DictionaryManager::lookupExact(const std::string &word) const {
  std::vector<LookupEntry> all;
  for (const auto &b : m_backends) {
    if (b->info().status != "loaded") {
      continue;
    }
    auto part = b->lookupExact(word);
    all.insert(all.end(), std::make_move_iterator(part.begin()),
               std::make_move_iterator(part.end()));
  }
  return all;
}

} // namespace translator
