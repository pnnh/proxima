#pragma once

#include "types.h"

#include <QString>

namespace mttranslate {

/**
 * 纯函数窗口几何计算器：处理 Pinned、FollowMouse（含四边翻转与屏幕工作区裁剪）
 * 及 DockLeft/DockRight（紧贴锚点左右外侧并等高）定位逻辑，便于无头单测。
 */
class WindowPlacement {
public:
  [[nodiscard]] static PlacementResult compute(const PlacementInput &input);
  [[nodiscard]] static bool isWaylandPlatform(const QString &platformName);
};

} // namespace mttranslate
