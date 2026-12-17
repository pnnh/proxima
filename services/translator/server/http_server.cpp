#include "server/http_server.h"

#include "core/word_extractor.h"

#include <arpa/inet.h>
#include <cctype>
#include <cstring>
#include <netinet/in.h>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <sys/socket.h>
#include <workflow/HttpMessage.h>
#include <workflow/WFHttpServer.h>

namespace translator {
namespace {

std::string stripQuery(const char *uri) {
  if (!uri) {
    return "/";
  }
  const std::string full(uri);
  const size_t q = full.find('?');
  return (q == std::string::npos) ? full : full.substr(0, q);
}

bool isBlank(const std::string &s) {
  return std::all_of(s.begin(), s.end(), [](unsigned char c) {
    return std::isspace(c) != 0;
  });
}

void writeJsonResponse(protocol::HttpResponse *resp, const char *statusCode,
                       const char *reasonPhrase, const nlohmann::json &body) {
  resp->set_http_version("HTTP/1.1");
  resp->set_status_code(statusCode);
  resp->set_reason_phrase(reasonPhrase);
  resp->set_header_pair("Content-Type", "application/json; charset=utf-8");
  resp->set_header_pair("Connection", "close");
  resp->append_output_body(body.dump());
}

} // namespace

TranslatorHttpServer::TranslatorHttpServer(const DictionaryManager &dictManager,
                                           const ITranslationProvider &provider)
    : m_dictManager(dictManager), m_provider(provider) {}

TranslatorHttpServer::~TranslatorHttpServer() { stop(); }

bool TranslatorHttpServer::start(uint16_t port) {
  stop();

  m_server = std::make_unique<WFHttpServer>([this](WFHttpTask *task) {
    auto *req = task->get_req();
    auto *resp = task->get_resp();

    const std::string method = req->get_method() ? req->get_method() : "";
    const std::string path = stripQuery(req->get_request_uri());

    if (path == "/health") {
      if (method != "GET") {
        writeJsonResponse(resp, "405", "Method Not Allowed",
                          {{"error", "method_not_allowed"},
                           {"message", "不支持的请求方法"}});
        return;
      }
      writeJsonResponse(resp, "200", "OK",
                        {{"status", "ok"},
                         {"service", "translator"},
                         {"version", "0.1.0"},
                         {"dictionariesLoaded", m_dictManager.loadedCount()}});
      return;
    }

    if (path == "/v1/dictionaries") {
      if (method != "GET") {
        writeJsonResponse(resp, "405", "Method Not Allowed",
                          {{"error", "method_not_allowed"},
                           {"message", "不支持的请求方法"}});
        return;
      }
      nlohmann::json arr = nlohmann::json::array();
      for (const auto &d : m_dictManager.dictionaries()) {
        arr.push_back({{"id", d.id},
                       {"name", d.name},
                       {"format", d.format},
                       {"path", d.path},
                       {"status", d.status},
                       {"error", d.error}});
      }
      writeJsonResponse(resp, "200", "OK", {{"dictionaries", arr}});
      return;
    }

    if (path == "/v1/lookup") {
      if (method != "POST") {
        writeJsonResponse(resp, "405", "Method Not Allowed",
                          {{"error", "method_not_allowed"},
                           {"message", "不支持的请求方法"}});
        return;
      }
      const void *bodyPtr = nullptr;
      size_t bodyLen = 0;
      req->get_parsed_body(&bodyPtr, &bodyLen);
      const std::string rawBody(
        bodyPtr ? static_cast<const char *>(bodyPtr) : "", bodyLen);

      nlohmann::json j;
      try {
        j = nlohmann::json::parse(rawBody);
      } catch (const std::exception &) {
        writeJsonResponse(resp, "400", "Bad Request",
                          {{"error", "invalid_request"},
                           {"message", "请求体不是合法的 JSON"}});
        return;
      }

      if (!j.is_object()) {
        writeJsonResponse(resp, "400", "Bad Request",
                          {{"error", "invalid_request"},
                           {"message", "请求体必须为 JSON 对象"}});
        return;
      }

      std::string matchedWord;
      if (j.contains("text") && j["text"].is_string()) {
        const std::string text = j["text"].get<std::string>();
        if (!j.contains("cursorOffset") || !j["cursorOffset"].is_number_integer()) {
          writeJsonResponse(resp, "400", "Bad Request",
                            {{"error", "invalid_request"},
                             {"message", "传 text 时必须提供整数 cursorOffset"}});
          return;
        }
        const int cursorOffset = j["cursorOffset"].get<int>();
        std::string extractErr;
        const auto extracted = extractWordAtCursor(
          text, cursorOffset,
          [this](const std::string &w) { return m_dictManager.hasWord(w); },
          &extractErr);
        if (!extracted.has_value()) {
          writeJsonResponse(resp, "400", "Bad Request",
                            {{"error", "invalid_request"},
                             {"message", extractErr}});
          return;
        }
        matchedWord = *extracted;
      } else if (j.contains("word") && j["word"].is_string()) {
        matchedWord = j["word"].get<std::string>();
        if (isBlank(matchedWord)) {
          writeJsonResponse(resp, "400", "Bad Request",
                            {{"error", "invalid_request"},
                             {"message", "word 不能为空"}});
          return;
        }
      } else {
        writeJsonResponse(resp, "400", "Bad Request",
                          {{"error", "invalid_request"},
                           {"message", "缺少 word 或 text 字段"}});
        return;
      }

      const auto entries =
        matchedWord.empty() ? std::vector<LookupEntry>{}
                            : m_dictManager.lookupExact(matchedWord);
      nlohmann::json entriesJson = nlohmann::json::array();
      for (const auto &e : entries) {
        entriesJson.push_back({{"headword", e.headword},
                               {"phonetic", e.phonetic},
                               {"definition", e.definition},
                               {"dictionary", e.dictionary}});
      }
      writeJsonResponse(resp, "200", "OK",
                        {{"found", !entries.empty()},
                         {"matchedWord", matchedWord},
                         {"entries", entriesJson}});
      return;
    }

    if (path == "/v1/translate") {
      if (method != "POST") {
        writeJsonResponse(resp, "405", "Method Not Allowed",
                          {{"error", "method_not_allowed"},
                           {"message", "不支持的请求方法"}});
        return;
      }
      const void *bodyPtr = nullptr;
      size_t bodyLen = 0;
      req->get_parsed_body(&bodyPtr, &bodyLen);
      const std::string rawBody(
        bodyPtr ? static_cast<const char *>(bodyPtr) : "", bodyLen);

      nlohmann::json j;
      try {
        j = nlohmann::json::parse(rawBody);
      } catch (const std::exception &) {
        writeJsonResponse(resp, "400", "Bad Request",
                          {{"error", "invalid_request"},
                           {"message", "请求体不是合法的 JSON"}});
        return;
      }

      if (!j.is_object() || !j.contains("text") || !j["text"].is_string()) {
        writeJsonResponse(resp, "400", "Bad Request",
                          {{"error", "invalid_request"},
                           {"message", "缺少 text 字段"}});
        return;
      }
      const std::string text = j["text"].get<std::string>();
      if (isBlank(text)) {
        writeJsonResponse(resp, "400", "Bad Request",
                          {{"error", "invalid_request"},
                           {"message", "text 不能为空"}});
        return;
      }

      TranslateRequest treq;
      treq.text = text;
      if (j.contains("from") && j["from"].is_string()) {
        treq.from = j["from"].get<std::string>();
      }
      if (j.contains("to") && j["to"].is_string()) {
        treq.to = j["to"].get<std::string>();
      }

      const TranslateResponse tresp = m_provider.translate(treq);
      writeJsonResponse(resp, "200", "OK",
                        {{"status", tresp.status},
                         {"provider", tresp.provider},
                         {"translatedText", tresp.translatedText},
                         {"message", tresp.message}});
      return;
    }

    writeJsonResponse(resp, "404", "Not Found",
                      {{"error", "not_found"}, {"message", "未知接口路径"}});
  });

  if (m_server->start(AF_INET, "127.0.0.1", port) != 0) {
    spdlog::error("translator_server failed to bind 127.0.0.1:{}", port);
    m_server.reset();
    m_boundPort = 0;
    return false;
  }

  struct sockaddr_storage ss{};
  socklen_t len = sizeof(ss);
  if (m_server->get_listen_addr(reinterpret_cast<struct sockaddr *>(&ss), &len) ==
          0 &&
      ss.ss_family == AF_INET) {
    const auto *sin = reinterpret_cast<const struct sockaddr_in *>(&ss);
    m_boundPort = ntohs(sin->sin_port);
  } else {
    m_boundPort = port;
  }
  return true;
}

void TranslatorHttpServer::stop() {
  if (m_server) {
    m_server->shutdown();
    m_server->wait_finish();
    m_server.reset();
  }
  m_boundPort = 0;
}

uint16_t TranslatorHttpServer::boundPort() const { return m_boundPort; }

} // namespace translator
