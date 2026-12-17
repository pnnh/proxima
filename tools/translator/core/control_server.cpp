#include "control_server.h"

#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpSocket>

namespace mttranslate {

namespace {

bool parseAnchorObject(const QJsonObject &obj, AnchorGeometry &out) {
  if (!obj.contains(QLatin1String("x")) || !obj.contains(QLatin1String("y")) ||
      !obj.contains(QLatin1String("width")) ||
      !obj.contains(QLatin1String("height"))) {
    return false;
  }
  const QJsonValue vx = obj.value(QLatin1String("x"));
  const QJsonValue vy = obj.value(QLatin1String("y"));
  const QJsonValue vw = obj.value(QLatin1String("width"));
  const QJsonValue vh = obj.value(QLatin1String("height"));
  if (!vx.isDouble() || !vy.isDouble() || !vw.isDouble() || !vh.isDouble()) {
    return false;
  }
  out.x = vx.toInt();
  out.y = vy.toInt();
  out.width = vw.toInt();
  out.height = vh.toInt();
  return out.isValid();
}

bool parseOptionalCursor(const QJsonObject &obj, bool &hasCursor, QPoint &pos,
                         QString &errMsg) {
  const bool hasX = obj.contains(QLatin1String("cursorX"));
  const bool hasY = obj.contains(QLatin1String("cursorY"));
  if (hasX != hasY) {
    errMsg = QStringLiteral("cursorX 与 cursorY 必须成对提供");
    return false;
  }
  if (hasX) {
    const QJsonValue vx = obj.value(QLatin1String("cursorX"));
    const QJsonValue vy = obj.value(QLatin1String("cursorY"));
    if (!vx.isDouble() || !vy.isDouble()) {
      errMsg = QStringLiteral("cursorX 与 cursorY 必须为数字");
      return false;
    }
    hasCursor = true;
    pos = QPoint(vx.toInt(), vy.toInt());
  }
  return true;
}

} // namespace

ControlServer::ControlServer(QObject *parent) : QObject(parent) {
  connect(&m_server, &QTcpServer::newConnection, this,
          &ControlServer::onNewConnection);
}

ControlServer::~ControlServer() { stop(); }

void ControlServer::setHealthCallback(HealthCallback cb) {
  m_healthCb = std::move(cb);
}
void ControlServer::setLookupCallback(LookupCallback cb) {
  m_lookupCb = std::move(cb);
}
void ControlServer::setAnchorCallback(AnchorCallback cb) {
  m_anchorCb = std::move(cb);
}
void ControlServer::setModeCallback(ModeCallback cb) {
  m_modeCb = std::move(cb);
}
void ControlServer::setShowCallback(ShowCallback cb) {
  m_showCb = std::move(cb);
}
void ControlServer::setHideCallback(HideCallback cb) {
  m_hideCb = std::move(cb);
}

bool ControlServer::start(quint16 port, QString *errorMessage) {
  if (m_server.isListening()) {
    m_server.close();
  }
  if (!m_server.listen(QHostAddress::LocalHost, port)) {
    if (errorMessage) {
      *errorMessage = m_server.errorString();
    }
    return false;
  }
  return true;
}

void ControlServer::stop() {
  if (m_server.isListening()) {
    m_server.close();
  }
  for (auto it = m_buffers.begin(); it != m_buffers.end(); ++it) {
    if (QTcpSocket *sock = it.key()) {
      sock->disconnect(this);
      sock->close();
      sock->deleteLater();
    }
  }
  m_buffers.clear();
}

bool ControlServer::isListening() const { return m_server.isListening(); }

quint16 ControlServer::serverPort() const { return m_server.serverPort(); }

void ControlServer::onNewConnection() {
  while (QTcpSocket *socket = m_server.nextPendingConnection()) {
    m_buffers.insert(socket, QByteArray());
    connect(socket, &QTcpSocket::readyRead, this, &ControlServer::onReadyRead);
    connect(socket, &QTcpSocket::disconnected, this,
            &ControlServer::onDisconnected);
  }
}

void ControlServer::onReadyRead() {
  auto *socket = qobject_cast<QTcpSocket *>(sender());
  if (!socket) {
    return;
  }
  m_buffers[socket].append(socket->readAll());
  tryProcessBuffer(socket);
}

void ControlServer::onDisconnected() {
  auto *socket = qobject_cast<QTcpSocket *>(sender());
  if (!socket) {
    return;
  }
  m_buffers.remove(socket);
  socket->deleteLater();
}

void ControlServer::tryProcessBuffer(QTcpSocket *socket) {
  QByteArray &buf = m_buffers[socket];
  const int headerEnd = buf.indexOf("\r\n\r\n");
  if (headerEnd < 0) {
    return;
  }

  const QByteArray headerBlock = buf.left(headerEnd);
  const QList<QByteArray> lines = headerBlock.split('\n');
  if (lines.isEmpty()) {
    sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
              QStringLiteral("无效的 HTTP 请求头"));
    buf.clear();
    return;
  }

  const QList<QByteArray> requestLine = lines.first().trimmed().split(' ');
  if (requestLine.size() < 2) {
    sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
              QStringLiteral("无效的 HTTP 请求行"));
    buf.clear();
    return;
  }

  const QByteArray method = requestLine.at(0).toUpper();
  QByteArray path = requestLine.at(1);
  const int queryPos = path.indexOf('?');
  if (queryPos >= 0) {
    path = path.left(queryPos);
  }

  int contentLength = 0;
  for (int i = 1; i < lines.size(); ++i) {
    const QByteArray line = lines.at(i).trimmed();
    const int colonPos = line.indexOf(':');
    if (colonPos <= 0) {
      continue;
    }
    const QByteArray key = line.left(colonPos).trimmed().toLower();
    if (key == "content-length") {
      bool ok = false;
      const int val = line.mid(colonPos + 1).trimmed().toInt(&ok);
      if (!ok || val < 0) {
        sendError(socket, 400, "Bad Request",
                  QStringLiteral("invalid_request"),
                  QStringLiteral("非法的 Content-Length"));
        buf.clear();
        return;
      }
      contentLength = val;
    }
  }

  const int totalExpected = headerEnd + 4 + contentLength;
  if (buf.size() < totalExpected) {
    return;
  }

  const QByteArray body = buf.mid(headerEnd + 4, contentLength);
  buf.remove(0, totalExpected);
  handleRequest(socket, method, path, body);
}

void ControlServer::handleRequest(QTcpSocket *socket, const QByteArray &method,
                                  const QByteArray &path,
                                  const QByteArray &body) {
  if (path == "/health") {
    if (method != "GET") {
      sendError(socket, 405, "Method Not Allowed",
                QStringLiteral("method_not_allowed"),
                QStringLiteral("不支持的请求方法"));
      return;
    }
    const HealthSnapshot snap = m_healthCb ? m_healthCb() : HealthSnapshot{};
    QJsonObject obj;
    obj.insert(QStringLiteral("status"), QStringLiteral("ok"));
    obj.insert(QStringLiteral("service"), QStringLiteral("mt-translate"));
    obj.insert(QStringLiteral("version"), QStringLiteral("0.1.0"));
    obj.insert(QStringLiteral("mode"), snap.mode);
    obj.insert(QStringLiteral("visible"), snap.visible);
    obj.insert(QStringLiteral("globalPositioningSupported"),
               snap.globalPositioningSupported);
    sendJsonResponse(socket, 200, "OK",
                     QJsonDocument(obj).toJson(QJsonDocument::Compact));
    return;
  }

  if (path == "/v1/lookup") {
    if (method != "POST") {
      sendError(socket, 405, "Method Not Allowed",
                QStringLiteral("method_not_allowed"),
                QStringLiteral("不支持的请求方法"));
      return;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
      sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
                QStringLiteral("请求体必须为合法 JSON 对象"));
      return;
    }
    const QJsonObject obj = doc.object();
    LookupCommand cmd;
    cmd.word = obj.value(QStringLiteral("word")).toString();
    cmd.text = obj.value(QStringLiteral("text")).toString();
    if (cmd.word.trimmed().isEmpty() && cmd.text.trimmed().isEmpty()) {
      sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
                QStringLiteral("word 与 text 不可同时为空"));
      return;
    }
    if (obj.contains(QStringLiteral("cursorOffset"))) {
      const QJsonValue offsetVal = obj.value(QStringLiteral("cursorOffset"));
      if (!offsetVal.isDouble()) {
        sendError(socket, 400, "Bad Request",
                  QStringLiteral("invalid_request"),
                  QStringLiteral("cursorOffset 必须为整数"));
        return;
      }
      const int offset = offsetVal.toInt(-1);
      if (offset < 0 ||
          (!cmd.text.isEmpty() && offset > cmd.text.length())) {
        sendError(socket, 400, "Bad Request",
                  QStringLiteral("invalid_request"),
                  QStringLiteral("cursorOffset 超出文本长度范围"));
        return;
      }
      cmd.hasCursorOffset = true;
      cmd.cursorOffset = offset;
    }

    QString errMsg;
    if (!parseOptionalCursor(obj, cmd.hasCursorPos, cmd.cursorPos, errMsg)) {
      sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
                errMsg);
      return;
    }

    if (obj.contains(QStringLiteral("anchorRect"))) {
      const QJsonValue anchorVal = obj.value(QStringLiteral("anchorRect"));
      if (!anchorVal.isObject() ||
          !parseAnchorObject(anchorVal.toObject(), cmd.anchor)) {
        sendError(socket, 400, "Bad Request",
                  QStringLiteral("invalid_request"),
                  QStringLiteral("anchorRect 参数非法"));
        return;
      }
      cmd.hasAnchor = true;
    }

    cmd.show = obj.value(QStringLiteral("show")).toBool(true);

    const quint64 reqId = m_lookupCb ? m_lookupCb(cmd) : 0;
    QJsonObject resp;
    resp.insert(QStringLiteral("accepted"), true);
    resp.insert(QStringLiteral("requestId"), static_cast<qint64>(reqId));
    sendJsonResponse(socket, 202, "Accepted",
                     QJsonDocument(resp).toJson(QJsonDocument::Compact));
    return;
  }

  if (path == "/v1/anchor") {
    if (method != "POST") {
      sendError(socket, 405, "Method Not Allowed",
                QStringLiteral("method_not_allowed"),
                QStringLiteral("不支持的请求方法"));
      return;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
      sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
                QStringLiteral("请求体必须为合法 JSON 对象"));
      return;
    }
    AnchorGeometry anchor;
    if (!parseAnchorObject(doc.object(), anchor)) {
      sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
                QStringLiteral("anchor 坐标或宽高非法"));
      return;
    }
    if (m_anchorCb) {
      m_anchorCb(anchor);
    }
    sendJsonResponse(socket, 200, "OK", QByteArrayLiteral("{\"ok\":true}"));
    return;
  }

  if (path == "/v1/mode") {
    if (method != "POST") {
      sendError(socket, 405, "Method Not Allowed",
                QStringLiteral("method_not_allowed"),
                QStringLiteral("不支持的请求方法"));
      return;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
      sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
                QStringLiteral("请求体必须为合法 JSON 对象"));
      return;
    }
    const QString modeStr = doc.object().value(QStringLiteral("mode")).toString();
    bool ok = false;
    const WindowMode mode = windowModeFromString(modeStr, &ok);
    if (!ok) {
      sendError(socket, 400, "Bad Request", QStringLiteral("invalid_request"),
                QStringLiteral("未知定位模式"));
      return;
    }
    if (m_modeCb) {
      m_modeCb(mode);
    }
    QJsonObject resp;
    resp.insert(QStringLiteral("ok"), true);
    resp.insert(QStringLiteral("mode"), windowModeToString(mode));
    sendJsonResponse(socket, 200, "OK",
                     QJsonDocument(resp).toJson(QJsonDocument::Compact));
    return;
  }

  if (path == "/v1/show") {
    if (method != "POST") {
      sendError(socket, 405, "Method Not Allowed",
                QStringLiteral("method_not_allowed"),
                QStringLiteral("不支持的请求方法"));
      return;
    }
    ShowCommand cmd;
    const QByteArray trimmed = body.trimmed();
    if (!trimmed.isEmpty()) {
      QJsonParseError parseError;
      const QJsonDocument doc = QJsonDocument::fromJson(trimmed, &parseError);
      if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        sendError(socket, 400, "Bad Request",
                  QStringLiteral("invalid_request"),
                  QStringLiteral("请求体必须为合法 JSON 对象"));
        return;
      }
      const QJsonObject obj = doc.object();
      QString errMsg;
      if (!parseOptionalCursor(obj, cmd.hasCursorPos, cmd.cursorPos, errMsg)) {
        sendError(socket, 400, "Bad Request",
                  QStringLiteral("invalid_request"), errMsg);
        return;
      }
      if (obj.contains(QStringLiteral("anchorRect"))) {
        const QJsonValue anchorVal = obj.value(QStringLiteral("anchorRect"));
        if (!anchorVal.isObject() ||
            !parseAnchorObject(anchorVal.toObject(), cmd.anchor)) {
          sendError(socket, 400, "Bad Request",
                    QStringLiteral("invalid_request"),
                    QStringLiteral("anchorRect 参数非法"));
          return;
        }
        cmd.hasAnchor = true;
      }
      cmd.activate = obj.value(QStringLiteral("activate")).toBool(false);
    }
    if (m_showCb) {
      m_showCb(cmd);
    }
    sendJsonResponse(socket, 200, "OK",
                     QByteArrayLiteral("{\"ok\":true,\"visible\":true}"));
    return;
  }

  if (path == "/v1/hide") {
    if (method != "POST") {
      sendError(socket, 405, "Method Not Allowed",
                QStringLiteral("method_not_allowed"),
                QStringLiteral("不支持的请求方法"));
      return;
    }
    if (m_hideCb) {
      m_hideCb();
    }
    sendJsonResponse(socket, 200, "OK",
                     QByteArrayLiteral("{\"ok\":true,\"visible\":false}"));
    return;
  }

  sendError(socket, 404, "Not Found", QStringLiteral("not_found"),
            QStringLiteral("未知控制接口路径"));
}

void ControlServer::sendJsonResponse(QTcpSocket *socket, int statusCode,
                                     const QByteArray &statusText,
                                     const QByteArray &jsonBody) {
  QByteArray header;
  header.append("HTTP/1.1 ");
  header.append(QByteArray::number(statusCode));
  header.append(' ');
  header.append(statusText);
  header.append("\r\nContent-Type: application/json; charset=utf-8\r\n");
  header.append("Content-Length: ");
  header.append(QByteArray::number(jsonBody.size()));
  header.append("\r\nConnection: close\r\n\r\n");
  socket->write(header);
  socket->write(jsonBody);
  socket->flush();
  socket->disconnectFromHost();
}

void ControlServer::sendError(QTcpSocket *socket, int statusCode,
                              const QByteArray &statusText,
                              const QString &errorCode,
                              const QString &message) {
  QJsonObject obj;
  obj.insert(QStringLiteral("error"), errorCode);
  obj.insert(QStringLiteral("message"), message);
  sendJsonResponse(socket, statusCode, statusText,
                   QJsonDocument(obj).toJson(QJsonDocument::Compact));
}

} // namespace mttranslate
