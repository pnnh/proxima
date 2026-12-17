#pragma once

#include "types.h"

#include <QObject>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVariantList>

namespace mttranslate {

class TranslatorClient;

/**
 * 供 QML 绑定的取词翻译窗口核心控制器：
 * 编排查词状态机、防乱序校验、三种定位模式状态以及外部控制指令。
 */
class LookupController : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString status READ status NOTIFY lookupChanged)
  Q_PROPERTY(QString queryText READ queryText NOTIFY lookupChanged)
  Q_PROPERTY(QString matchedWord READ matchedWord NOTIFY lookupChanged)
  Q_PROPERTY(QVariantList entries READ entries NOTIFY lookupChanged)
  Q_PROPERTY(QString errorDetail READ errorDetail NOTIFY lookupChanged)
  Q_PROPERTY(QString mode READ mode NOTIFY modeChanged)
  Q_PROPERTY(bool globalPositioningSupported READ globalPositioningSupported
                 CONSTANT)
  Q_PROPERTY(bool windowVisible READ windowVisible WRITE setWindowVisible NOTIFY
                 windowVisibleChanged)

public:
  explicit LookupController(TranslatorClient *client,
                            bool globalPositioningSupported = true,
                            QObject *parent = nullptr);

  [[nodiscard]] QString status() const;
  [[nodiscard]] QString queryText() const;
  [[nodiscard]] QString matchedWord() const;
  [[nodiscard]] QVariantList entries() const;
  [[nodiscard]] QString errorDetail() const;
  [[nodiscard]] QString mode() const;
  [[nodiscard]] WindowMode windowMode() const;
  [[nodiscard]] bool globalPositioningSupported() const;
  [[nodiscard]] bool windowVisible() const;

  void setWindowVisible(bool visible);

  /// 过滤空白/纯标点后发起查词，无效输入返回 0
  Q_INVOKABLE quint64 lookupWord(const QString &word);

  /// 切换定位模式（"pinned" | "follow_mouse" | "dock_left" | "dock_right"）
  Q_INVOKABLE void setMode(const QString &modeStr);
  void setWindowMode(WindowMode mode);

  /// 用户手动拖动标题栏时，若处于跟随或吸附模式则自动回退为置顶模式
  Q_INVOKABLE void notifyUserDragged();

  /// 计算当前模式下窗口的目标几何
  [[nodiscard]] QRect computePlacement(const QRect &currentRect,
                                       const QRect &availableGeometry) const;
  [[nodiscard]] QPoint placementReferencePoint() const;

  quint64 handleLookupCommand(const LookupCommand &cmd);
  void updateAnchor(const AnchorGeometry &anchor);
  void updateCursor(const QPoint &pos);
  void handleShowCommand(const ShowCommand &cmd);
  void handleHideCommand();

signals:
  void lookupChanged();
  void modeChanged();
  void windowVisibleChanged();
  void placementRequested();
  void showRequested(bool activate);
  void hideRequested();

private slots:
  void onLookupFinished(const mttranslate::LookupResult &result);

private:
  [[nodiscard]] static bool isEffectiveQuery(const QString &text);

  TranslatorClient *m_client{nullptr};
  bool m_globalPositioningSupported{true};
  bool m_windowVisible{true};

  WindowMode m_mode{WindowMode::Pinned};
  AnchorGeometry m_anchorRect;
  QPoint m_cursorPos;
  bool m_hasCursor{false};

  LookupStatus m_status{LookupStatus::Idle};
  quint64 m_activeRequestId{0};
  QString m_queryText;
  QString m_matchedWord;
  QVariantList m_entries;
  QString m_errorDetail;
};

} // namespace mttranslate
