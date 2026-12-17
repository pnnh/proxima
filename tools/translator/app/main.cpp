#include "control_server.h"
#include "language_manager.h"
#include "lookup_controller.h"
#include "translator_client.h"
#include "types.h"
#include "window_placement.h"

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QEventLoop>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QScreen>
#include <QTimer>
#include <QUrl>
#include <QWindow>
#include <iostream>

namespace {

/// 端口被占用时执行单例探测：若为同类 MTTranslate 实例则激活窗口并返回 true
bool tryActivateExistingInstance(quint16 port, bool &occupiedByOther) {
  occupiedByOther = false;
  QNetworkAccessManager nam;
  QEventLoop loop;
  QTimer timeoutTimer;
  timeoutTimer.setSingleShot(true);

  const QUrl healthUrl(
      QStringLiteral("http://127.0.0.1:%1/health").arg(port));
  QNetworkRequest healthReq(healthUrl);
  healthReq.setTransferTimeout(800);
  QNetworkReply *healthReply = nam.get(healthReq);

  QObject::connect(healthReply, &QNetworkReply::finished, &loop,
                   &QEventLoop::quit);
  QObject::connect(&timeoutTimer, &QTimer::timeout, &loop, &QEventLoop::quit);
  timeoutTimer.start(850);
  loop.exec();

  if (!healthReply->isFinished() ||
      healthReply->error() != QNetworkReply::NoError) {
    healthReply->abort();
    healthReply->deleteLater();
    occupiedByOther = true;
    return false;
  }

  const QJsonDocument doc = QJsonDocument::fromJson(healthReply->readAll());
  healthReply->deleteLater();
  if (!doc.isObject() ||
      doc.object().value(QStringLiteral("service")).toString() !=
          QLatin1String("mt-translate")) {
    occupiedByOther = true;
    return false;
  }

  // 发送 POST /v1/show 激活已有实例
  QEventLoop showLoop;
  QTimer showTimeout;
  showTimeout.setSingleShot(true);
  const QUrl showUrl(
      QStringLiteral("http://127.0.0.1:%1/v1/show").arg(port));
  QNetworkRequest showReq(showUrl);
  showReq.setHeader(QNetworkRequest::ContentTypeHeader,
                    QStringLiteral("application/json; charset=utf-8"));
  showReq.setTransferTimeout(800);
  QNetworkReply *showReply =
      nam.post(showReq, QByteArrayLiteral("{\"activate\":true}"));

  QObject::connect(showReply, &QNetworkReply::finished, &showLoop,
                   &QEventLoop::quit);
  QObject::connect(&showTimeout, &QTimer::timeout, &showLoop,
                   &QEventLoop::quit);
  showTimeout.start(850);
  showLoop.exec();
  showReply->deleteLater();
  return true;
}

} // namespace

int main(int argc, char *argv[]) {
  QGuiApplication app(argc, argv);
  app.setApplicationName(QStringLiteral("MTTranslate"));
  app.setApplicationDisplayName(QStringLiteral("MTTranslate"));
  app.setApplicationVersion(QStringLiteral("0.1.0"));
  app.setQuitOnLastWindowClosed(false);

  QCommandLineParser parser;
  parser.setApplicationDescription(QStringLiteral("独立取词翻译窗口"));
  parser.addHelpOption();
  parser.addVersionOption();

  const QCommandLineOption serviceUrlOpt(
      QStringLiteral("service-url"),
      QStringLiteral("本地翻译服务地址（默认 http://127.0.0.1:18900）"),
      QStringLiteral("url"),
      QStringLiteral("http://127.0.0.1:%1")
          .arg(mttranslate::kDefaultServicePort));
  const QCommandLineOption controlPortOpt(
      QStringLiteral("control-port"),
      QStringLiteral("本地控制接收端口（默认 18901）"), QStringLiteral("port"),
      QString::number(mttranslate::kDefaultControlPort));
  const QCommandLineOption hiddenOpt(QStringLiteral("hidden"),
                                     QStringLiteral("启动时隐藏窗口"));

  parser.addOption(serviceUrlOpt);
  parser.addOption(controlPortOpt);
  parser.addOption(hiddenOpt);
  parser.process(app);

  bool portOk = false;
  const int parsedPort = parser.value(controlPortOpt).toInt(&portOk);
  if (!portOk || parsedPort < 0 || parsedPort > 65535) {
    std::cerr << "无效控制端口参数: "
              << parser.value(controlPortOpt).toStdString() << "\n";
    return 1;
  }
  const auto controlPort = static_cast<quint16>(parsedPort);

  mttranslate::TranslatorClient client;
  const QUrl serviceUrl(parser.value(serviceUrlOpt));
  if (!serviceUrl.isValid() || serviceUrl.scheme().isEmpty()) {
    std::cerr << "无效翻译服务地址: "
              << parser.value(serviceUrlOpt).toStdString() << "\n";
    return 1;
  }
  client.setBaseUrl(serviceUrl);

  const bool globalPosSupported =
      !mttranslate::WindowPlacement::isWaylandPlatform(app.platformName());
  mttranslate::LookupController controller(&client, globalPosSupported);

  mttranslate::ControlServer controlServer;
  QString bindErr;
  if (!controlServer.start(controlPort, &bindErr)) {
    bool occupiedByOther = false;
    if (controlPort > 0 &&
        tryActivateExistingInstance(controlPort, occupiedByOther)) {
      return 0;
    }
    std::cerr << "无法绑定控制端口 " << controlPort << ": "
              << bindErr.toStdString() << "\n";
    return 1;
  }

  controlServer.setHealthCallback([&controller]() {
    mttranslate::HealthSnapshot snap;
    snap.mode = controller.mode();
    snap.visible = controller.windowVisible();
    snap.globalPositioningSupported = controller.globalPositioningSupported();
    return snap;
  });
  controlServer.setLookupCallback(
      [&controller](const mttranslate::LookupCommand &cmd) {
        return controller.handleLookupCommand(cmd);
      });
  controlServer.setAnchorCallback(
      [&controller](const mttranslate::AnchorGeometry &anchor) {
        controller.updateAnchor(anchor);
      });
  controlServer.setModeCallback([&controller](mttranslate::WindowMode mode) {
    controller.setWindowMode(mode);
  });
  controlServer.setShowCallback(
      [&controller](const mttranslate::ShowCommand &cmd) {
        controller.handleShowCommand(cmd);
      });
  controlServer.setHideCallback(
      [&controller]() { controller.handleHideCommand(); });

  LanguageManager languageManager;
  languageManager.applyLanguage();

  QQmlApplicationEngine engine;
  languageManager.attachEngine(&engine);
  engine.rootContext()->setContextProperty(QStringLiteral("languageManager"),
                                           &languageManager);
  engine.rootContext()->setContextProperty(QStringLiteral("lookupController"),
                                           &controller);
  languageManager.startWatching();

  engine.loadFromModule(QStringLiteral("MTTranslateApp"),
                        QStringLiteral("TranslatePopupWindow"));
  if (engine.rootObjects().isEmpty()) {
    return 1;
  }

  auto *window = qobject_cast<QWindow *>(engine.rootObjects().first());
  if (!window) {
    return 1;
  }

  const auto applyPlacement = [&controller, window]() {
    const QPoint refPoint = controller.placementReferencePoint();
    QScreen *screen = refPoint.isNull()
                          ? window->screen()
                          : QGuiApplication::screenAt(refPoint);
    if (!screen) {
      screen = QGuiApplication::primaryScreen();
    }
    if (!screen) {
      return;
    }
    const QRect current = window->geometry();
    const QRect target =
        controller.computePlacement(current, screen->availableGeometry());
    if (target != current) {
      window->setGeometry(target);
    }
  };

  QObject::connect(window, &QWindow::visibleChanged, &controller,
                   &mttranslate::LookupController::setWindowVisible);
  QObject::connect(&controller,
                   &mttranslate::LookupController::placementRequested, window,
                   applyPlacement);
  QObject::connect(&controller, &mttranslate::LookupController::showRequested,
                   window, [window, applyPlacement](bool activate) {
                     applyPlacement();
                     window->show();
                     if (activate) {
                       window->requestActivate();
                     }
                   });
  QObject::connect(&controller, &mttranslate::LookupController::hideRequested,
                   window, &QWindow::hide);

  if (parser.isSet(hiddenOpt)) {
    window->hide();
  }

  return app.exec();
}
