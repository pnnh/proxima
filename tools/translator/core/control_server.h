#pragma once

#include "types.h"

#include <QByteArray>
#include <QHash>
#include <QObject>
#include <QTcpServer>
#include <functional>

class QTcpSocket;

namespace mttranslate {

struct HealthSnapshot {
  QString mode{QStringLiteral("pinned")};
  bool visible{true};
  bool globalPositioningSupported{true};
};

/**
 * 监听 127.0.0.1 的轻量级 HTTP/1.1 + JSON 控制接收端，
 * 供外部进程推送查词、主窗口锚点几何、定位模式与显隐指令。
 */
class ControlServer : public QObject {
  Q_OBJECT

public:
  using HealthCallback = std::function<HealthSnapshot()>;
  using LookupCallback = std::function<quint64(const LookupCommand &)>;
  using AnchorCallback = std::function<void(const AnchorGeometry &)>;
  using ModeCallback = std::function<void(WindowMode)>;
  using ShowCallback = std::function<void(const ShowCommand &)>;
  using HideCallback = std::function<void()>;

  explicit ControlServer(QObject *parent = nullptr);
  ~ControlServer() override;

  void setHealthCallback(HealthCallback cb);
  void setLookupCallback(LookupCallback cb);
  void setAnchorCallback(AnchorCallback cb);
  void setModeCallback(ModeCallback cb);
  void setShowCallback(ShowCallback cb);
  void setHideCallback(HideCallback cb);

  bool start(quint16 port = kDefaultControlPort,
             QString *errorMessage = nullptr);
  void stop();
  [[nodiscard]] bool isListening() const;
  [[nodiscard]] quint16 serverPort() const;

private slots:
  void onNewConnection();
  void onReadyRead();
  void onDisconnected();

private:
  void tryProcessBuffer(QTcpSocket *socket);
  void handleRequest(QTcpSocket *socket, const QByteArray &method,
                     const QByteArray &path, const QByteArray &body);
  static void sendJsonResponse(QTcpSocket *socket, int statusCode,
                               const QByteArray &statusText,
                               const QByteArray &jsonBody);
  static void sendError(QTcpSocket *socket, int statusCode,
                        const QByteArray &statusText, const QString &errorCode,
                        const QString &message);

  QTcpServer m_server;
  QHash<QTcpSocket *, QByteArray> m_buffers;

  HealthCallback m_healthCb;
  LookupCallback m_lookupCb;
  AnchorCallback m_anchorCb;
  ModeCallback m_modeCb;
  ShowCallback m_showCb;
  HideCallback m_hideCb;
};

} // namespace mttranslate
