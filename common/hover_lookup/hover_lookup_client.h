#pragma once

#include <QNetworkAccessManager>
#include <QObject>
#include <QRect>
#include <QString>
#include <QTimer>
#include <QUrl>

/**
 * 跨应用悬停取词协调客户端（供 MTProxima 与 MTPdf 共同复用）：
 * 负责悬停防抖、长上下文截取、同查询键去重、主窗口锚点节流同步、
 * MTTranslate 进程探测/自动拉起及非阻塞 HTTP/JSON 推送。
 */
class HoverLookupClient : public QObject {
  Q_OBJECT
  Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
  Q_PROPERTY(
      QUrl controlUrl READ controlUrl WRITE setControlUrl NOTIFY controlUrlChanged)

public:
  explicit HoverLookupClient(QString fallbackExecutable = {},
                             QObject *parent = nullptr);

  [[nodiscard]] bool enabled() const;
  void setEnabled(bool enabled);

  [[nodiscard]] QUrl controlUrl() const;
  void setControlUrl(const QUrl &url);

  void setDebounceMs(int ms);
  void setAnchorThrottleMs(int ms);
  void setAutoLaunchEnabled(bool on);

  /// 截取光标前后 radius 字符（优先收紧到当前行换行符），返回截取文本并输出局部偏移
  [[nodiscard]] static QString clipContext(const QString &text,
                                           int cursorOffset, int &outOffset,
                                           int radius = 120);

  /// 过滤空白及纯标点文本
  [[nodiscard]] static bool isEffectiveText(const QString &text);

  /// 上报内容区悬停事件，开启开关后经防抖推送到 MTTranslate
  Q_INVOKABLE void reportHover(const QString &text, int cursorOffset,
                               int globalX, int globalY,
                               const QString &sourceType = QStringLiteral("text"));

  /// 鼠标离开内容区或落入空白处时取消待触发的防抖查询
  Q_INVOKABLE void cancelHover();

  /// 主窗口移动或改变大小时同步全局几何矩形（内部节流）
  Q_INVOKABLE void updateAnchor(int x, int y, int width, int height);

signals:
  void enabledChanged();
  void controlUrlChanged();

private slots:
  void onDebounceTimeout();
  void onAnchorTimeout();

private:
  struct PendingHover {
    QString clippedText;
    int cursorOffset{0};
    int globalX{0};
    int globalY{0};
    QString sourceType;
    QString queryKey;
  };

  void probeOrLaunchTranslator();
  [[nodiscard]] QString resolveTranslatorExecutable() const;
  void postJson(const QString &path, const QJsonObject &body,
                int timeoutMs = 1000);

  QNetworkAccessManager m_nam;
  QString m_fallbackExecutable;
  QUrl m_controlUrl{QStringLiteral("http://127.0.0.1:18901")};
  bool m_enabled{false};
  bool m_autoLaunchEnabled{true};

  int m_debounceMs{250};
  int m_anchorThrottleMs{50};
  QTimer m_debounceTimer;
  QTimer m_anchorTimer;

  PendingHover m_pendingHover;
  bool m_hasPendingHover{false};
  QString m_lastQueryKey;

  QRect m_pendingAnchor;
  bool m_hasPendingAnchor{false};
  QRect m_lastSentAnchor;
};
