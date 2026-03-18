
#include "tests/cases.h"
#include <QDebug>
#include <QQmlDebuggingEnabler>
#include <QtQuick>
#include <iostream>
#include <spdlog/spdlog.h>

#include <QApplication>
#include <QTimer>

#include <thread>

int showQtWindow() {
  QQmlApplicationEngine engine;
  engine.loadFromModule("quick", "Main");

  const auto &rootObjects = engine.rootObjects();
  if (rootObjects.isEmpty()) {
    qWarning() << "No root objects loaded!";
    return -1;
  }

  QObject *root = rootObjects.first();
  QQuickWindow *window = qobject_cast<QQuickWindow *>(root);

  if (!window) {
    qWarning() << "Root object is not a QQuickWindow!";
    // 如果你的 Main 是 Item 或其他，尝试找 Window
    window = root->findChild<QQuickWindow *>();
  }

  if (window) {
    window->setTitle("Proxima - Debug");
    window->resize(1024, 768); // 强制大小
    window->setX(100);
    window->setY(100);
    window->show();
    window->raise();
    window->requestActivate();

    qDebug() << "Window shown, visibility:" << window->isVisible();
    qDebug() << "Window geometry:" << window->geometry();
  } else {
    qWarning() << "Failed to find QQuickWindow!";
  }

  // QMetaObject::invokeMethod(root, "sayHello");
  return 0;
}

int main(int argc, char *argv[]) {

  std::cout << "Hello, World!" << std::endl;

  std::cout << "current path: " << std::filesystem::current_path() << std::endl;
  printf("arguments: %d,%s\n", argc, argv[1]);
  if (argc > 1) {
    std::string caseName = argv[1];

    std::cout << "selected case: " << caseName << " " << caseName << std::endl;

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
  std::cerr << "Hello, World333333!" << std::endl;
  qDebug() << "Hello, World444444!";

  QApplication app(argc, argv);
  app.setApplicationDisplayName(
      QStringLiteral("This example is powered by qmltc!"));

  showQtWindow();

  return app.exec();
}
