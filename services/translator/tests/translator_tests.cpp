#include "core/html_sanitizer.h"
#include "core/translation_provider.h"
#include "core/word_extractor.h"
#include "dict/dictionary_manager.h"
#include "dict/mdx/mdx_dictionary.h"
#include "dict/sqlite/sqlite_dictionary.h"
#include "server/http_server.h"

#include <arpa/inet.h>
#include <cassert>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <sqlite3.h>
#include <string>
#include <sys/socket.h>
#include <unistd.h>
#include <vector>
#include <zlib.h>

namespace {

void appendBE32(std::vector<uint8_t> &out, uint32_t v) {
  out.push_back(static_cast<uint8_t>((v >> 24) & 0xFF));
  out.push_back(static_cast<uint8_t>((v >> 16) & 0xFF));
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  out.push_back(static_cast<uint8_t>(v & 0xFF));
}

void appendBE64(std::vector<uint8_t> &out, uint64_t v) {
  appendBE32(out, static_cast<uint32_t>(v >> 32));
  appendBE32(out, static_cast<uint32_t>(v & 0xFFFFFFFFULL));
}

void appendBE16(std::vector<uint8_t> &out, uint16_t v) {
  out.push_back(static_cast<uint8_t>((v >> 8) & 0xFF));
  out.push_back(static_cast<uint8_t>(v & 0xFF));
}

std::vector<uint8_t> makeZlibBlock(const std::vector<uint8_t> &plain) {
  uLongf compBound = compressBound(static_cast<uLong>(plain.size()));
  std::vector<uint8_t> comp(compBound);
  const int rc = compress2(comp.data(), &compBound, plain.data(),
                           static_cast<uLong>(plain.size()), Z_DEFAULT_COMPRESSION);
  assert(rc == Z_OK);
  comp.resize(compBound);

  std::vector<uint8_t> block;
  // compType = 0x02000000 (little endian: 0x02 0x00 0x00 0x00) + adler32(4B)
  block.push_back(0x02);
  block.push_back(0x00);
  block.push_back(0x00);
  block.push_back(0x00);
  uLong adler = adler32(0L, Z_NULL, 0);
  adler = adler32(adler, plain.data(), static_cast<uInt>(plain.size()));
  appendBE32(block, static_cast<uint32_t>(adler));
  block.insert(block.end(), comp.begin(), comp.end());
  return block;
}

void writeSampleMdx(const std::filesystem::path &path) {
  struct Rec {
    std::string key;
    std::string val;
  };
  const std::vector<Rec> recs = {
    {"hello", "<script>bad()</script><b>Hello</b><br/>你好 &amp; 世界"},
    {"hi", "@@@LINK=hello"},
    {"loopA", "@@@LINK=loopB"},
    {"loopB", "@@@LINK=loopA"},
    {"资源管理器", "<div>file explorer</div>"},
  };

  // 1. 构建 record plain & key block plain
  std::vector<uint8_t> recPlain;
  std::vector<uint8_t> keyBlockPlain;
  for (const auto &r : recs) {
    const uint64_t offset = recPlain.size();
    recPlain.insert(recPlain.end(), r.val.begin(), r.val.end());
    recPlain.push_back(0);

    appendBE64(keyBlockPlain, offset);
    keyBlockPlain.insert(keyBlockPlain.end(), r.key.begin(), r.key.end());
    keyBlockPlain.push_back(0);
  }

  const auto keyBlockComp = makeZlibBlock(keyBlockPlain);
  const auto recBlockComp = makeZlibBlock(recPlain);

  // 2. 构建 key_block_info plain
  std::vector<uint8_t> keyBlockInfoPlain;
  appendBE64(keyBlockInfoPlain, recs.size());
  appendBE16(keyBlockInfoPlain, static_cast<uint16_t>(recs.front().key.size()));
  keyBlockInfoPlain.insert(keyBlockInfoPlain.end(), recs.front().key.begin(),
                           recs.front().key.end());
  keyBlockInfoPlain.push_back(0);
  appendBE16(keyBlockInfoPlain, static_cast<uint16_t>(recs.back().key.size()));
  keyBlockInfoPlain.insert(keyBlockInfoPlain.end(), recs.back().key.begin(),
                           recs.back().key.end());
  keyBlockInfoPlain.push_back(0);
  appendBE64(keyBlockInfoPlain, keyBlockComp.size());
  appendBE64(keyBlockInfoPlain, keyBlockPlain.size());
  const auto keyBlockInfoComp = makeZlibBlock(keyBlockInfoPlain);

  // 3. 构建 UTF-16LE XML 头
  const std::string xml =
    "<Dictionary GeneratedByEngineVersion=\"2.0\" Encoding=\"UTF-8\" "
    "Encrypted=\"0\" Title=\"SampleMDX\"/>";
  std::vector<uint8_t> headerUtf16;
  for (unsigned char c : xml) {
    headerUtf16.push_back(c);
    headerUtf16.push_back(0x00);
  }

  std::vector<uint8_t> out;
  appendBE32(out, static_cast<uint32_t>(headerUtf16.size()));
  out.insert(out.end(), headerUtf16.begin(), headerUtf16.end());
  appendBE32(out, 0); // header adler32

  // keyword section header (5 * 8 = 40 bytes + 4 bytes adler32)
  appendBE64(out, 1);
  appendBE64(out, recs.size());
  appendBE64(out, keyBlockInfoPlain.size());
  appendBE64(out, keyBlockInfoComp.size());
  appendBE64(out, keyBlockComp.size());
  appendBE32(out, 0); // key header adler32

  out.insert(out.end(), keyBlockInfoComp.begin(), keyBlockInfoComp.end());
  out.insert(out.end(), keyBlockComp.begin(), keyBlockComp.end());

  // record section header (4 * 8 = 32 bytes)
  appendBE64(out, 1);
  appendBE64(out, recs.size());
  appendBE64(out, 16); // rec block info size (comp + decomp)
  appendBE64(out, recBlockComp.size());

  appendBE64(out, recBlockComp.size());
  appendBE64(out, recPlain.size());
  out.insert(out.end(), recBlockComp.begin(), recBlockComp.end());

  std::ofstream ofs(path, std::ios::binary);
  ofs.write(reinterpret_cast<const char *>(out.data()),
            static_cast<std::streamsize>(out.size()));
}

void writeSampleSqlite(const std::filesystem::path &path) {
  std::filesystem::remove(path);
  sqlite3 *db = nullptr;
  assert(sqlite3_open(path.c_str(), &db) == SQLITE_OK);
  const char *sql =
    "CREATE TABLE stardict(word TEXT PRIMARY KEY, phonetic TEXT, "
    "definition TEXT, translation TEXT, pos TEXT);"
    "INSERT INTO stardict VALUES('explorer','ɪkˈsplɔːrə(r)','one who explores','n. 探险家；资源管理器','n');"
    "INSERT INTO stardict VALUES('管理','','','manage; management','v');";
  char *err = nullptr;
  const int rc = sqlite3_exec(db, sql, nullptr, nullptr, &err);
  if (rc != SQLITE_OK) {
    std::cerr << "sqlite err: " << (err ? err : "") << "\n";
    sqlite3_free(err);
    assert(false);
  }
  sqlite3_close(db);
}

std::string httpRequest(uint16_t port, const std::string &method,
                        const std::string &path, const std::string &body = "") {
  const int fd = socket(AF_INET, SOCK_STREAM, 0);
  assert(fd >= 0);

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

  const int connRc =
    connect(fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr));
  assert(connRc == 0);

  std::string req = method + " " + path + " HTTP/1.1\r\n"
                    "Host: 127.0.0.1\r\n"
                    "Connection: close\r\n";
  if (!body.empty()) {
    req += "Content-Type: application/json\r\n"
           "Content-Length: " +
           std::to_string(body.size()) + "\r\n";
  }
  req += "\r\n" + body;

  const ssize_t sent = send(fd, req.data(), req.size(), 0);
  assert(sent == static_cast<ssize_t>(req.size()));

  std::string resp;
  char buf[4096];
  for (;;) {
    const ssize_t n = recv(fd, buf, sizeof(buf), 0);
    if (n <= 0) {
      break;
    }
    resp.append(buf, static_cast<size_t>(n));
  }
  close(fd);
  return resp;
}

std::string extractHttpBody(const std::string &raw) {
  const size_t pos = raw.find("\r\n\r\n");
  assert(pos != std::string::npos);
  return raw.substr(pos + 4);
}

} // namespace

int main() {
  const auto tmpDir =
    std::filesystem::temp_directory_path() / "proxima_translator_tests";
  std::filesystem::create_directories(tmpDir);

  const auto mdxPath = tmpDir / "sample.mdx";
  const auto sqlitePath = tmpDir / "sample.sqlite";
  const auto brokenPath = tmpDir / "broken.mdx";

  writeSampleMdx(mdxPath);
  writeSampleSqlite(sqlitePath);
  {
    std::ofstream broken(brokenPath, std::ios::binary);
    broken << "not a valid mdx";
  }

  // 1. HtmlSanitizer
  {
    const std::string cleaned = translator::sanitizeHtml(
      "<style>x{}</style><p>Hello<br/>&amp; World</p><script>alert(1)</script>");
    assert(cleaned == "Hello\n& World");
  }

  // 2. SqliteDictionary
  {
    translator::SqliteDictionary sdict("d0", sqlitePath.string());
    assert(sdict.load());
    assert(sdict.hasWord("Explorer"));
    const auto res = sdict.lookupExact("Explorer");
    assert(res.size() == 1);
    assert(res[0].phonetic == "ɪkˈsplɔːrə(r)");
    assert(res[0].definition.find("资源管理器") != std::string::npos);
  }

  // 3. MdxDictionary + @LINK + 循环防死循环 + 损坏容错
  {
    translator::MdxDictionary mdict("d1", mdxPath.string());
    assert(mdict.load());
    assert(mdict.info().name == "SampleMDX");
    const auto hi = mdict.lookupExact("HI");
    assert(hi.size() == 1);
    assert(hi[0].definition == "Hello\n你好 & 世界");

    // 循环重定向必须安全返回空而不崩溃
    const auto loop = mdict.lookupExact("loopA");
    assert(loop.empty());

    translator::MdxDictionary bdict("d2", brokenPath.string());
    assert(!bdict.load());
    assert(bdict.info().status == "error");
  }

  // 4. DictionaryManager + WordExtractor（中英上下文最大匹配）
  translator::DictionaryManager mgr;
  mgr.addDictionaryFile(sqlitePath.string());
  mgr.addDictionaryFile(mdxPath.string());
  mgr.addDictionaryFile(brokenPath.string());
  assert(mgr.loadedCount() == 2);
  assert(mgr.dictionaries().size() == 3);

  {
    auto hasFn = [&mgr](const std::string &w) { return mgr.hasWord(w); };
    const auto en =
      translator::extractWordAtCursor("Use cross-platform explorer.", 22, hasFn);
    assert(en.has_value() && *en == "explorer");

    const auto zh = translator::extractWordAtCursor(
      "跨平台资源管理器项目", 4, hasFn);
    assert(zh.has_value() && *zh == "资源管理器");

    std::string err;
    const auto oob = translator::extractWordAtCursor("abc", 99, hasFn, &err);
    assert(!oob.has_value() && !err.empty());
  }

  // 5. HTTP 端到端测试
  {
    translator::NullTranslationProvider provider;
    translator::TranslatorHttpServer server(mgr, provider);
    assert(server.start(0));
    const uint16_t port = server.boundPort();
    assert(port > 0);

    const auto health = nlohmann::json::parse(
      extractHttpBody(httpRequest(port, "GET", "/health")));
    assert(health["status"] == "ok");
    assert(health["dictionariesLoaded"] == 2);

    const auto dicts = nlohmann::json::parse(
      extractHttpBody(httpRequest(port, "GET", "/v1/dictionaries")));
    assert(dicts["dictionaries"].size() == 3);

    const auto lookupZh = nlohmann::json::parse(extractHttpBody(httpRequest(
      port, "POST", "/v1/lookup",
      R"({"text":"跨平台资源管理器项目","cursorOffset":4})")));
    assert(lookupZh["found"] == true);
    assert(lookupZh["matchedWord"] == "资源管理器");

    const auto translateResp = nlohmann::json::parse(extractHttpBody(
      httpRequest(port, "POST", "/v1/translate",
                  R"({"text":"Hello world","from":"en","to":"zh"})")));
    assert(translateResp["status"] == "provider_unavailable");

    const auto badReq = httpRequest(port, "POST", "/v1/lookup",
                                    R"({"text":"abc","cursorOffset":99})");
    assert(badReq.find("400 Bad Request") != std::string::npos);

    const auto notFound = httpRequest(port, "GET", "/unknown");
    assert(notFound.find("404 Not Found") != std::string::npos);

    server.stop();
  }

  std::filesystem::remove_all(tmpDir);
  std::cout << "All translator_tests passed!\n";
  return 0;
}
