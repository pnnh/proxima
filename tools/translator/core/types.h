#pragma once

#include <QList>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QtGlobal>

namespace mttranslate {

/// 默认服务与窗口常量
constexpr quint16 kDefaultServicePort = 18900;
constexpr quint16 kDefaultControlPort = 18901;
constexpr int kDefaultWindowWidth = 320;
constexpr int kDefaultWindowHeight = 440;
constexpr int kDefaultTimeoutMs = 3000;

/// 窗口定位模式
enum class WindowMode {
  Pinned,      ///< 自由置顶，可按住标题栏拖动
  FollowMouse, ///< 跟随鼠标光标，防越界与不抢焦点
  DockLeft,    ///< 吸附在 MTProxima 主窗口左侧且等高
  DockRight    ///< 吸附在 MTProxima 主窗口右侧且等高
};

[[nodiscard]] inline QString windowModeToString(WindowMode mode) {
  switch (mode) {
  case WindowMode::Pinned:
    return QStringLiteral("pinned");
  case WindowMode::FollowMouse:
    return QStringLiteral("follow_mouse");
  case WindowMode::DockLeft:
    return QStringLiteral("dock_left");
  case WindowMode::DockRight:
    return QStringLiteral("dock_right");
  }
  return QStringLiteral("pinned");
}

[[nodiscard]] inline WindowMode windowModeFromString(const QString &str,
                                                     bool *ok = nullptr) {
  if (ok) {
    *ok = true;
  }
  if (str == QLatin1String("pinned")) {
    return WindowMode::Pinned;
  }
  if (str == QLatin1String("follow_mouse")) {
    return WindowMode::FollowMouse;
  }
  if (str == QLatin1String("dock_left")) {
    return WindowMode::DockLeft;
  }
  if (str == QLatin1String("dock_right")) {
    return WindowMode::DockRight;
  }
  if (ok) {
    *ok = false;
  }
  return WindowMode::Pinned;
}

/// 查词展示状态
enum class LookupStatus {
  Idle,
  Loading,
  Found,
  NotFound,
  ServiceUnavailable,
  Error
};

[[nodiscard]] inline QString lookupStatusToString(LookupStatus status) {
  switch (status) {
  case LookupStatus::Idle:
    return QStringLiteral("idle");
  case LookupStatus::Loading:
    return QStringLiteral("loading");
  case LookupStatus::Found:
    return QStringLiteral("found");
  case LookupStatus::NotFound:
    return QStringLiteral("not_found");
  case LookupStatus::ServiceUnavailable:
    return QStringLiteral("service_unavailable");
  case LookupStatus::Error:
    return QStringLiteral("error");
  }
  return QStringLiteral("idle");
}

/// MTProxima 主窗口锚点几何
struct AnchorGeometry {
  int x{0};
  int y{0};
  int width{0};
  int height{0};

  [[nodiscard]] bool isValid() const { return width > 0 && height > 0; }
  [[nodiscard]] QRect toRect() const { return QRect(x, y, width, height); }
};

/// 窗口几何计算输入
struct PlacementInput {
  WindowMode mode{WindowMode::Pinned};
  QRect currentRect{0, 0, kDefaultWindowWidth, kDefaultWindowHeight};
  QPoint cursorPos;
  bool hasCursor{false};
  AnchorGeometry anchorRect;
  QRect availableGeometry;
  bool globalPositioningSupported{true};
  int minWidth{260};
  int minHeight{320};
  QPoint cursorOffset{16, 16};
};

/// 窗口几何计算结果
struct PlacementResult {
  bool shouldMove{false};
  QRect targetRect;
};

/// 单条词典释义视图
struct LookupEntryView {
  QString headword;
  QString phonetic;
  QString definition;
  QString dictionary;
};

/// 查词结果模型
struct LookupResult {
  quint64 requestId{0};
  LookupStatus status{LookupStatus::Idle};
  QString matchedWord;
  QList<LookupEntryView> entries;
  QString errorDetail;
};

/// 外部查词控制指令
struct LookupCommand {
  QString word;
  QString text;
  int cursorOffset{-1};
  bool hasCursorOffset{false};
  bool hasCursorPos{false};
  QPoint cursorPos;
  bool hasAnchor{false};
  AnchorGeometry anchor;
  bool show{true};
};

/// 外部显隐控制指令
struct ShowCommand {
  bool hasCursorPos{false};
  QPoint cursorPos;
  bool hasAnchor{false};
  AnchorGeometry anchor;
  bool activate{false};
};

} // namespace mttranslate
