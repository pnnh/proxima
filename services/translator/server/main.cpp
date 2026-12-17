#include "core/translation_provider.h"
#include "core/types.h"
#include "dict/dictionary_manager.h"
#include "server/http_server.h"

#include <csignal>
#include <iostream>
#include <spdlog/spdlog.h>
#include <string>
#include <workflow/WFFacilities.h>

namespace {
WFFacilities::WaitGroup g_waitGroup(1);

void signalHandler(int /*sig*/) { g_waitGroup.done(); }

void printUsage(const char *prog) {
  std::cout << "用法: " << prog
            << " [--port <端口>] [--dict <词典路径>] [--dict-dir <词典目录>]\n";
}
} // namespace

int main(int argc, char *argv[]) {
  translator::ServerConfig cfg;

  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--help" || arg == "-h") {
      printUsage(argv[0]);
      return 0;
    }
    if (arg == "--port" && i + 1 < argc) {
      try {
        const int p = std::stoi(argv[++i]);
        if (p < 0 || p > 65535) {
          std::cerr << "无效端口: " << p << "\n";
          return 1;
        }
        cfg.port = static_cast<uint16_t>(p);
      } catch (...) {
        std::cerr << "无法解析端口参数\n";
        return 1;
      }
    } else if (arg == "--dict" && i + 1 < argc) {
      cfg.dictPaths.emplace_back(argv[++i]);
    } else if (arg == "--dict-dir" && i + 1 < argc) {
      cfg.dictDirs.emplace_back(argv[++i]);
    } else {
      std::cerr << "未知参数: " << arg << "\n";
      printUsage(argv[0]);
      return 1;
    }
  }

  translator::DictionaryManager dictManager;
  for (const auto &p : cfg.dictPaths) {
    dictManager.addDictionaryFile(p);
  }
  for (const auto &d : cfg.dictDirs) {
    dictManager.addDictionaryDirectory(d);
  }

  for (const auto &info : dictManager.dictionaries()) {
    if (info.status == "loaded") {
      spdlog::info("Loaded dictionary [{}] ({}): {}", info.name, info.format,
                   info.path);
    } else {
      spdlog::warn("Failed to load dictionary ({}): {} -> {}", info.format,
                   info.path, info.error);
    }
  }

  translator::NullTranslationProvider provider;
  translator::TranslatorHttpServer server(dictManager, provider);
  if (!server.start(cfg.port)) {
    return 1;
  }

  std::cout << "translator_server listening on http://127.0.0.1:"
            << server.boundPort() << std::endl;

  std::signal(SIGINT, signalHandler);
  std::signal(SIGTERM, signalHandler);
  g_waitGroup.wait();

  server.stop();
  return 0;
}
