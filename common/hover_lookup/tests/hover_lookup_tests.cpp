#include "hover_lookup_client.h"

#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTest>

namespace {

struct RecordedRequest {
  QByteArray method;
  QByteArray path;
  QJsonObject json;
};

class MockControlServer : public QObject {
  Q_OBJECT
public:
  explicit MockControlServer(QObject *parent = nullptr) : QObject(parent) {
    connect(&m_server, &QTcpServer::newConnection, this, [this]() {
      while (QTcpSocket *sock = m_server.nextPendingConnection()) {
        connect(sock, &QTcpSocket::readyRead, this, [this, sock]() {
          m_buffers[sock].append(sock->readAll());
          QByteArray &buf = m_buffers[sock];
          const int headerEnd = buf.indexOf("\r\n\r\n");
          if (headerEnd < 0) {
            return;
          }
          const QByteArray headers = buf.left(headerEnd);
          const QList<QByteArray> lines = headers.split('\n');
          const QList<QByteArray> reqLine = lines.first().trimmed().split(' ');
          int contentLen = 0;
          for (int i = 1; i < lines.size(); ++i) {
            const QByteArray line = lines.at(i).trimmed();
            const int colon = line.indexOf(':');
            if (colon > 0 &&
                line.left(colon).trimmed().toLower() == "content-length") {
              contentLen = line.mid(colon + 1).trimmed().toInt();
            }
          }
          if (buf.size() < headerEnd + 4 + contentLen) {
            return;
          }
          const QByteArray body = buf.mid(headerEnd + 4, contentLen);
          buf.remove(0, headerEnd + 4 + contentLen);
          RecordedRequest rec;
          rec.method = reqLine.value(0).toUpper();
          rec.path = reqLine.value(1);
          if (!body.trimmed().isEmpty()) {
            rec.json = QJsonDocument::fromJson(body).object();
          }
          m_requests.append(rec);

          const QByteArray respBody = QByteArrayLiteral("{\"status\":\"ok\"}");
          sock->write("HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nContent-Length: " +
                      QByteArray::number(respBody.size()) +
                      "\r\nConnection: close\r\n\r\n" + respBody);
          sock->flush();
          sock->disconnectFromHost();
        });
        connect(sock, &QTcpSocket::disconnected, sock, &QObject::deleteLater);
      }
    });
  }

  bool start() { return m_server.listen(QHostAddress::LocalHost, 0); }
  quint16 port() const { return m_server.serverPort(); }
  const QList<RecordedRequest> &requests() const { return m_requests; }
  void clearRequests() { m_requests.clear(); }

private:
  QTcpServer m_server;
  QHash<QTcpSocket *, QByteArray> m_buffers;
  QList<RecordedRequest> m_requests;
};

} // namespace

class HoverLookupTests : public QObject {
  Q_OBJECT

private slots:
  void testClipContextAndEffectiveText();
  void testDisabledByDefaultNoRequests();
  void testDebounceAndDeduplication();
  void testBlankAndPunctuationIgnored();
  void testAnchorThrottleAndHideOnDisable();
  void testOfflineNonBlocking();
};

void HoverLookupTests::testClipContextAndEffectiveText() {
  QVERIFY(!HoverLookupClient::isEffectiveText(QStringLiteral("   \t\n ")));
  QVERIFY(!HoverLookupClient::isEffectiveText(QStringLiteral("...,,,!!")));
  QVERIFY(HoverLookupClient::isEffectiveText(QStringLiteral("hello")));
  QVERIFY(HoverLookupClient::isEffectiveText(QStringLiteral("你好")));

  const QString multiLine =
      QStringLiteral("first line\nsecond target line here\nthird line");
  int outOff = -1;
  const QString clipped =
      HoverLookupClient::clipContext(multiLine, 18, outOff, 120);
  QCOMPARE(clipped, QStringLiteral("second target line here"));
  QCOMPARE(outOff, 7);

  // 超长单行截取
  QString longLine(400, QLatin1Char('a'));
  longLine.replace(200, 5, QStringLiteral("hello"));
  int longOff = -1;
  const QString longClipped =
      HoverLookupClient::clipContext(longLine, 202, longOff, 50);
  QCOMPARE(longClipped.size(), 100);
  QCOMPARE(longOff, 50);
  QVERIFY(longClipped.contains(QStringLiteral("hello")));
}

void HoverLookupTests::testDisabledByDefaultNoRequests() {
  MockControlServer server;
  QVERIFY(server.start());

  HoverLookupClient client;
  client.setAutoLaunchEnabled(false);
  client.setDebounceMs(20);
  client.setControlUrl(
      QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.port())));

  QVERIFY(!client.enabled());
  client.reportHover(QStringLiteral("apple"), 2, 100, 200,
                     QStringLiteral("text"));
  client.updateAnchor(10, 20, 800, 600);
  QTest::qWait(60);
  QCOMPARE(server.requests().size(), 0);
}

void HoverLookupTests::testDebounceAndDeduplication() {
  MockControlServer server;
  QVERIFY(server.start());

  HoverLookupClient client;
  client.setAutoLaunchEnabled(false);
  client.setDebounceMs(50);
  client.setControlUrl(
      QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.port())));

  client.setEnabled(true);
  QTRY_COMPARE_WITH_TIMEOUT(server.requests().size(), 1, 1000);
  QCOMPARE(server.requests().first().path, QByteArray("/health"));
  server.clearRequests();

  // 连续快速划过多次，仅最后一次生效
  client.reportHover(QStringLiteral("first"), 1, 10, 10,
                     QStringLiteral("text"));
  client.reportHover(QStringLiteral("second"), 2, 20, 20,
                     QStringLiteral("text"));
  client.reportHover(QStringLiteral("explorer"), 3, 30, 40,
                     QStringLiteral("text"));

  QTRY_COMPARE_WITH_TIMEOUT(server.requests().size(), 1, 1000);
  QCOMPARE(server.requests().first().path, QByteArray("/v1/lookup"));
  QCOMPARE(server.requests().first().json.value(QStringLiteral("text"))
               .toString(),
           QStringLiteral("explorer"));
  QCOMPARE(server.requests().first().json.value(QStringLiteral("cursorOffset"))
               .toInt(),
           3);
  QCOMPARE(
      server.requests().first().json.value(QStringLiteral("cursorX")).toInt(),
      30);

  // 同查询键去重，不重复发送
  server.clearRequests();
  client.reportHover(QStringLiteral("explorer"), 3, 31, 41,
                     QStringLiteral("text"));
  QTest::qWait(90);
  QCOMPARE(server.requests().size(), 0);
}

void HoverLookupTests::testBlankAndPunctuationIgnored() {
  MockControlServer server;
  QVERIFY(server.start());

  HoverLookupClient client;
  client.setAutoLaunchEnabled(false);
  client.setDebounceMs(30);
  client.setControlUrl(
      QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.port())));
  client.setEnabled(true);
  QTRY_COMPARE_WITH_TIMEOUT(server.requests().size(), 1, 1000);
  server.clearRequests();

  client.reportHover(QStringLiteral("   "), 1, 10, 10, QStringLiteral("text"));
  client.reportHover(QStringLiteral("..."), 1, 10, 10, QStringLiteral("text"));
  client.reportHover(QStringLiteral("hello   world"), 6, 10, 10,
                     QStringLiteral("text")); // 空格处
  QTest::qWait(70);
  QCOMPARE(server.requests().size(), 0);
}

void HoverLookupTests::testAnchorThrottleAndHideOnDisable() {
  MockControlServer server;
  QVERIFY(server.start());

  HoverLookupClient client;
  client.setAutoLaunchEnabled(false);
  client.setAnchorThrottleMs(40);
  client.setControlUrl(
      QUrl(QStringLiteral("http://127.0.0.1:%1").arg(server.port())));
  client.setEnabled(true);
  QTRY_COMPARE_WITH_TIMEOUT(server.requests().size(), 1, 1000);
  QTest::qWait(30); // 等待客户端完成 /health 响应处理
  server.clearRequests();

  client.updateAnchor(10, 20, 800, 600);
  client.updateAnchor(30, 40, 820, 620);
  QTRY_COMPARE_WITH_TIMEOUT(server.requests().size(), 1, 1000);
  QCOMPARE(server.requests().first().path, QByteArray("/v1/anchor"));
  QCOMPARE(server.requests().first().json.value(QStringLiteral("x")).toInt(),
           30);
  QTest::qWait(30); // 等待客户端完成 /v1/anchor 响应处理

  server.clearRequests();
  client.setEnabled(false);
  QTRY_VERIFY_WITH_TIMEOUT(!server.requests().isEmpty(), 1000);
  QCOMPARE(server.requests().last().path, QByteArray("/v1/hide"));
}

void HoverLookupTests::testOfflineNonBlocking() {
  HoverLookupClient client;
  client.setAutoLaunchEnabled(false);
  client.setDebounceMs(20);
  client.setControlUrl(QUrl(QStringLiteral("http://127.0.0.1:1")));

  client.setEnabled(true);
  client.reportHover(QStringLiteral("offline"), 2, 10, 10,
                     QStringLiteral("text"));
  client.updateAnchor(0, 0, 500, 500);
  QTest::qWait(50);
  client.setEnabled(false);
  QVERIFY(!client.enabled());
}

QTEST_GUILESS_MAIN(HoverLookupTests)
#include "hover_lookup_tests.moc"
