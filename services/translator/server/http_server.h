#pragma once

#include "core/translation_provider.h"
#include "core/types.h"
#include "dict/dictionary_manager.h"

#include <cstdint>
#include <memory>
#include <workflow/WFHttpServer.h>

namespace translator {

/**
 * 基于 workflow WFHttpServer 的本地回环（127.0.0.1）HTTP/1.1 + JSON 服务。
 */
class TranslatorHttpServer {
public:
  TranslatorHttpServer(const DictionaryManager &dictManager,
                       const ITranslationProvider &provider);
  ~TranslatorHttpServer();

  TranslatorHttpServer(const TranslatorHttpServer &) = delete;
  TranslatorHttpServer &operator=(const TranslatorHttpServer &) = delete;

  bool start(uint16_t port);
  void stop();

  [[nodiscard]] uint16_t boundPort() const;

private:
  const DictionaryManager &m_dictManager;
  const ITranslationProvider &m_provider;
  std::unique_ptr<WFHttpServer> m_server;
  uint16_t m_boundPort{0};
};

} // namespace translator
