#include "control_server.h"
#include "lookup_controller.h"
#include "translator_client.h"
#include "types.h"
#include "window_placement.h"

#include <QEventLoop>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSignalSpy>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>
#include <QTimer>

using namespace mttranslate;

namespace {

struct HttpReply {
  int statusCode{0};
  QByteArray body;
};

HttpReply sendHttp(const QString &method, quint16 port, const QString &path,
                   const QByteArray &body = QByteArray()) {
  QNetworkAccessManager nam;
  QNetworkRequest req(
      QUrl(QStringLiteral("http://127.0.0.1:%1%2").arg(port).arg(path)));
  if (!body.isEmpty() || method == QLatin1String("POST")) {
    req.setHeader(QNetworkRequest::ContentTypeHeader,
                  QStringLiteral("application/json; charset=utf-8"));
  }

  QNetworkReply *reply = nullptr;
  if (method == QLatin1String("GET")) {
    reply = nam.get(req);
  } else if (method == QLatin1String("POST")) {
    reply = nam.post(req, body);
  } else {
    reply = nam.sendCustomRequest(req, method.toUtf8(), body);
  }

  QEventLoop loop;
  QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
  loop.exec();

  HttpReply res;
  res.statusCode =
      reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
  res.body = reply->readAll();
  reply->deleteLater();
  return res;
}

} // namespace

class MTTranslateTests : public QObject {
  Q_OBJECT

private slots:
  void testWindowModeAndStatusSerialization();
  void testPlacementPinnedAndWayland();
  void testPlacementFollowMouseAndEdgeFlip();
  void testPlacementDockLeftAndRight();
  void testControlServerEndpointsAndErrors();
  void testTranslatorClientAndOutOfOrderGuard();
};

void MTTranslateTests::testWindowModeAndStatusSerialization() {
  bool ok = false;
  QCOMPARE(windowModeFromString(QStringLiteral("pinned"), &ok),
           WindowMode::Pinned);
  QVERIFY(ok);
  QCOMPARE(windowModeFromString(QStringLiteral("follow_mouse"), &ok),
           WindowMode::FollowMouse);
  QVERIFY(ok);
  QCOMPARE(windowModeFromString(QStringLiteral("dock_left"), &ok),
           WindowMode::DockLeft);
  QVERIFY(ok);
  QCOMPARE(windowModeFromString(QStringLiteral("dock_right"), &ok),
           WindowMode::DockRight);
  QVERIFY(ok);
  windowModeFromString(QStringLiteral("invalid"), &ok);
  QVERIFY(!ok);

  QCOMPARE(windowModeToString(WindowMode::DockLeft),
           QStringLiteral("dock_left"));
  QCOMPARE(lookupStatusToString(LookupStatus::ServiceUnavailable),
           QStringLiteral("service_unavailable"));
}

void MTTranslateTests::testPlacementPinnedAndWayland() {
  PlacementInput input;
  input.mode = WindowMode::Pinned;
  input.currentRect = QRect(100, 100, 320, 440);
  input.availableGeometry = QRect(0, 0, 1920, 1080);
  input.cursorPos = QPoint(500, 500);
  input.hasCursor = true;
  QVERIFY(!WindowPlacement::compute(input).shouldMove);

  input.mode = WindowMode::FollowMouse;
  input.globalPositioningSupported = false;
  QVERIFY(!WindowPlacement::compute(input).shouldMove);

  QVERIFY(WindowPlacement::isWaylandPlatform(QStringLiteral("wayland")));
  QVERIFY(WindowPlacement::isWaylandPlatform(QStringLiteral("wayland-egl")));
  QVERIFY(!WindowPlacement::isWaylandPlatform(QStringLiteral("cocoa")));
}

void MTTranslateTests::testPlacementFollowMouseAndEdgeFlip() {
  PlacementInput input;
  input.mode = WindowMode::FollowMouse;
  input.currentRect = QRect(0, 0, 320, 440);
  input.availableGeometry = QRect(0, 25, 1440, 875); // bottom = 900
  input.hasCursor = true;

  // 常规居中区域：向右下偏移 (+16, +16)
  input.cursorPos = QPoint(300, 200);
  PlacementResult normal = WindowPlacement::compute(input);
  QVERIFY(normal.shouldMove);
  QCOMPARE(normal.targetRect, QRect(316, 216, 320, 440));

  // 靠近右下角：自动翻转到光标左上方且不越出工作区
  input.cursorPos = QPoint(1400, 860);
  PlacementResult edge = WindowPlacement::compute(input);
  QVERIFY(edge.shouldMove);
  QVERIFY(edge.targetRect.right() <= input.availableGeometry.right());
  QVERIFY(edge.targetRect.bottom() <= input.availableGeometry.bottom());
  QVERIFY(edge.targetRect.left() >= input.availableGeometry.left());
  QVERIFY(edge.targetRect.top() >= input.availableGeometry.top());

  // 副屏（负坐标）工作区边界测试
  input.availableGeometry = QRect(-1920, 0, 1920, 1080);
  input.cursorPos = QPoint(-50, 900);
  PlacementResult multiScreen = WindowPlacement::compute(input);
  QVERIFY(multiScreen.shouldMove);
  QVERIFY(input.availableGeometry.contains(multiScreen.targetRect));
}

void MTTranslateTests::testPlacementDockLeftAndRight() {
  PlacementInput input;
  input.currentRect = QRect(0, 0, 320, 440);
  input.availableGeometry = QRect(0, 0, 1440, 900);
  input.anchorRect = AnchorGeometry{400, 100, 700, 620};

  // 左侧空间充足：紧贴左外侧且高度等于 anchorRect.height
  input.mode = WindowMode::DockLeft;
  PlacementResult dockLeft = WindowPlacement::compute(input);
  QVERIFY(dockLeft.shouldMove);
  QCOMPARE(dockLeft.targetRect, QRect(80, 100, 320, 620));

  // 右侧空间充足：紧贴右外侧且高度等于 anchorRect.height
  input.mode = WindowMode::DockRight;
  PlacementResult dockRight = WindowPlacement::compute(input);
  QVERIFY(dockRight.shouldMove);
  QCOMPARE(dockRight.targetRect, QRect(1100, 100, 320, 620));

  // 锚点紧贴屏幕最左侧时，DockLeft 自动翻转到右侧
  input.mode = WindowMode::DockLeft;
  input.anchorRect = AnchorGeometry{20, 80, 700, 600};
  PlacementResult flippedRight = WindowPlacement::compute(input);
  QVERIFY(flippedRight.shouldMove);
  QCOMPARE(flippedRight.targetRect, QRect(720, 80, 320, 600));
}

void MTTranslateTests::testControlServerEndpointsAndErrors() {
  TranslatorClient client;
  LookupController controller(&client, true);
  ControlServer server;

  bool showCalled = false;
  bool hideCalled = false;
  server.setHealthCallback([&controller]() {
    HealthSnapshot snap;
    snap.mode = controller.mode();
    snap.visible = controller.windowVisible();
    snap.globalPositioningSupported = controller.globalPositioningSupported();
    return snap;
  });
  server.setLookupCallback([&controller](const LookupCommand &cmd) {
    return controller.handleLookupCommand(cmd);
  });
  server.setAnchorCallback([&controller](const AnchorGeometry &anchor) {
    controller.updateAnchor(anchor);
  });
  server.setModeCallback(
      [&controller](WindowMode mode) { controller.setWindowMode(mode); });
  server.setShowCallback([&controller, &showCalled](const ShowCommand &cmd) {
    showCalled = true;
    controller.handleShowCommand(cmd);
  });
  server.setHideCallback([&controller, &hideCalled]() {
    hideCalled = true;
    controller.handleHideCommand();
  });

  QVERIFY(server.start(0));
  const quint16 port = server.serverPort();
  QVERIFY(port > 0);

  // GET /health
  const HttpReply health = sendHttp("GET", port, QStringLiteral("/health"));
  QCOMPARE(health.statusCode, 200);
  const QJsonObject healthObj =
      QJsonDocument::fromJson(health.body).object();
  QCOMPARE(healthObj.value(QStringLiteral("service")).toString(),
           QStringLiteral("mt-translate"));

  // POST /v1/mode
  const HttpReply modeOk =
      sendHttp("POST", port, QStringLiteral("/v1/mode"),
               QByteArrayLiteral("{\"mode\":\"dock_right\"}"));
  QCOMPARE(modeOk.statusCode, 200);
  QCOMPARE(controller.mode(), QStringLiteral("dock_right"));

  const HttpReply modeBad =
      sendHttp("POST", port, QStringLiteral("/v1/mode"),
               QByteArrayLiteral("{\"mode\":\"unknown\"}"));
  QCOMPARE(modeBad.statusCode, 400);

  // POST /v1/anchor
  const HttpReply anchorOk = sendHttp(
      "POST", port, QStringLiteral("/v1/anchor"),
      QByteArrayLiteral("{\"x\":100,\"y\":80,\"width\":900,\"height\":600}"));
  QCOMPARE(anchorOk.statusCode, 200);

  // POST /v1/lookup（正常 + 非法参数）
  const HttpReply lookupOk =
      sendHttp("POST", port, QStringLiteral("/v1/lookup"),
               QByteArrayLiteral("{\"word\":\"apple\",\"show\":true}"));
  QCOMPARE(lookupOk.statusCode, 202);
  QCOMPARE(controller.queryText(), QStringLiteral("apple"));

  const HttpReply lookupBad =
      sendHttp("POST", port, QStringLiteral("/v1/lookup"),
               QByteArrayLiteral("{\"word\":\"   \"}"));
  QCOMPARE(lookupBad.statusCode, 400);

  // POST /v1/show & /v1/hide
  QCOMPARE(sendHttp("POST", port, QStringLiteral("/v1/show"), "{}").statusCode,
           200);
  QVERIFY(showCalled);
  QCOMPARE(sendHttp("POST", port, QStringLiteral("/v1/hide"), "{}").statusCode,
           200);
  QVERIFY(hideCalled);

  // 404 & 405
  QCOMPARE(sendHttp("GET", port, QStringLiteral("/unknown")).statusCode, 404);
  QCOMPARE(sendHttp("GET", port, QStringLiteral("/v1/mode")).statusCode, 405);
}

void MTTranslateTests::testTranslatorClientAndOutOfOrderGuard() {
  // 1. 构造本地 mock translator_server
  QTcpServer mockServer;
  QVERIFY(mockServer.listen(QHostAddress::LocalHost, 0));
  const quint16 mockPort = mockServer.serverPort();

  QList<QTcpSocket *> pendingDelayed;
  QObject::connect(&mockServer, &QTcpServer::newConnection, &mockServer,
                   [&mockServer, &pendingDelayed]() {
                     while (QTcpSocket *sock = mockServer.nextPendingConnection()) {
                       QObject::connect(sock, &QTcpSocket::readyRead, sock,
                                        [sock, &pendingDelayed]() {
                         const QByteArray data = sock->readAll();
                         if (data.contains("\"word\":\"first_slow\"")) {
                           // 故意延迟响应，模拟乱序场景
                           pendingDelayed.append(sock);
                           QTimer::singleShot(120, sock, [sock]() {
                             if (sock->state() == QAbstractSocket::ConnectedState) {
                               const QByteArray json = QByteArrayLiteral(
                                   "{\"found\":true,\"matchedWord\":\"first_slow\","
                                   "\"entries\":[{\"headword\":\"first_slow\","
                                   "\"phonetic\":\"\",\"definition\":\"stale\","
                                   "\"dictionary\":\"Mock\"}]}");
                               sock->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " +
                                           QByteArray::number(json.size()) +
                                           "\r\nConnection: close\r\n\r\n" + json);
                               sock->flush();
                               sock->disconnectFromHost();
                             }
                           });
                           return;
                         }

                         QByteArray json;
                         if (data.contains("\"word\":\"missing\"")) {
                           json = QByteArrayLiteral(
                               "{\"found\":false,\"matchedWord\":\"missing\",\"entries\":[]}");
                         } else {
                           json = QByteArrayLiteral(
                               "{\"found\":true,\"matchedWord\":\"second_fast\","
                               "\"entries\":[{\"headword\":\"second_fast\","
                               "\"phonetic\":\"fast\",\"definition\":\"fresh definition\","
                               "\"dictionary\":\"MockDict\"}]}");
                         }
                         sock->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " +
                                     QByteArray::number(json.size()) +
                                     "\r\nConnection: close\r\n\r\n" + json);
                         sock->flush();
                         sock->disconnectFromHost();
                       });
                     }
                   });

  TranslatorClient client;
  client.setBaseUrl(
      QUrl(QStringLiteral("http://127.0.0.1:%1").arg(mockPort)));
  LookupController controller(&client, true);

  // 快速连发两次查词，验证最终仅保留第二次结果
  const quint64 id1 = controller.lookupWord(QStringLiteral("first_slow"));
  const quint64 id2 = controller.lookupWord(QStringLiteral("second_fast"));
  QVERIFY(id2 > id1);

  QTRY_COMPARE_WITH_TIMEOUT(controller.status(), QStringLiteral("found"), 2000);
  QTest::qWait(180); // 等待可能延迟到达的旧响应
  QCOMPARE(controller.matchedWord(), QStringLiteral("second_fast"));
  QCOMPARE(controller.entries().size(), 1);

  // 未命中
  controller.lookupWord(QStringLiteral("missing"));
  QTRY_COMPARE_WITH_TIMEOUT(controller.status(), QStringLiteral("not_found"),
                            2000);

  // 关闭服务后验证 ServiceUnavailable
  mockServer.close();
  controller.lookupWord(QStringLiteral("offline"));
  QTRY_COMPARE_WITH_TIMEOUT(controller.status(),
                            QStringLiteral("service_unavailable"), 2000);
}

QTEST_GUILESS_MAIN(MTTranslateTests)
#include "mttranslate_tests.moc"
