#include "tests/cases.h"
#include <QDebug>
#include <QQmlDebuggingEnabler>
#include <QtQuick>
#include <iostream>
#include <spdlog/spdlog.h>

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "language_manager.h"
#include "hover_lookup_client.h"

#include <filesystem>
#include <thread>

#ifdef PROXIMA_ENABLE_WEBENGINE
#include <QtWebEngineQuick/qtwebenginequickglobal.h>
#endif

#ifdef PROXIMA_ENABLE_PDF
#include <QtQml/qqmlextensionplugin.h>
#include "pdf_launcher.h"
Q_IMPORT_QML_PLUGIN(MTPdfPlugin)
#endif

int showQtWindow(QQmlApplicationEngine &engine) {
  engine.loadFromModule("quick", "Main");

  const auto &rootObjects = engine.rootObjects();
  if (rootObjects.isEmpty()) {
    qWarning() << "No root objects loaded!";
    return -1;
  }

  return 0;
}

int main(int argc, char *argv[]) {
  std::cout << "Hello, World!" << std::endl;

  std::cout << "current path: " << std::filesystem::current_path() << std::endl;
  if (argc > 1) {
    printf("arguments: %d,%s\n", argc, argv[1]);
    std::string caseName = argv[1];

    std::cout << "selected case: " << caseName << std::endl;

    auto caseResult = quark::tests::runCase(caseName);
    if (caseResult >= 0) {
      return 0;
    }
  }

#ifndef NDEBUG
  spdlog::set_level(spdlog::level::info);
#endif
  spdlog::debug("i love c++1");
  spdlog::info("i love c++2");
  spdlog::error("i love c++3");
  qInfo() << "test info";
  qWarning() << "test warning";

#ifdef PROXIMA_ENABLE_WEBENGINE
  QtWebEngineQuick::initialize();
#endif

  QApplication app(argc, argv);

  LanguageManager languageManager;
  languageManager.applyLanguage();

  auto updateDisplayName = [&app, &languageManager]() {
    app.setApplicationDisplayName(
      languageManager.effectiveLanguage() == QStringLiteral("zh_CN")
        ? QStringLiteral("希波万象")
        : QStringLiteral("HUABLE"));
  };
  updateDisplayName();
  QObject::connect(&languageManager, &LanguageManager::languageChanged, &app,
                   updateDisplayName);

  QQmlApplicationEngine engine;
  languageManager.attachEngine(&engine);
  engine.rootContext()->setContextProperty(QStringLiteral("languageManager"),
                                           &languageManager);
#ifdef PROXIMA_ENABLE_WEBENGINE
  engine.rootContext()->setContextProperty(QStringLiteral("proximaWebEngineEnabled"),
                                           true);
#else
  engine.rootContext()->setContextProperty(QStringLiteral("proximaWebEngineEnabled"),
                                           false);
#endif

#ifdef PROXIMA_ENABLE_PDF
  engine.rootContext()->setContextProperty(QStringLiteral("proximaPdfEnabled"),
                                           true);
#ifdef MTPDF_BUILD_EXECUTABLE
  PdfLauncher pdfLauncher(QStringLiteral(MTPDF_BUILD_EXECUTABLE));
#else
  PdfLauncher pdfLauncher;
#endif
  engine.rootContext()->setContextProperty(QStringLiteral("pdfLauncher"),
                                           &pdfLauncher);
#else
  engine.rootContext()->setContextProperty(QStringLiteral("proximaPdfEnabled"),
                                           false);
#endif

#ifdef MTTRANSLATE_BUILD_EXECUTABLE
  HoverLookupClient hoverLookupClient(
      QStringLiteral(MTTRANSLATE_BUILD_EXECUTABLE));
#else
  HoverLookupClient hoverLookupClient;
#endif
  engine.rootContext()->setContextProperty(QStringLiteral("hoverLookupClient"),
                                           &hoverLookupClient);

  showQtWindow(engine);

  return app.exec();
}
