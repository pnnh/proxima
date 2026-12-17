#include "window_placement.h"

#include <QtGlobal>

namespace mttranslate {

PlacementResult WindowPlacement::compute(const PlacementInput &input) {
  PlacementResult result;
  result.targetRect = input.currentRect;

  if (!input.globalPositioningSupported || input.mode == WindowMode::Pinned ||
      !input.availableGeometry.isValid()) {
    return result;
  }

  const QRect &avail = input.availableGeometry;
  const int availRight = avail.left() + avail.width();
  const int availBottom = avail.top() + avail.height();

  if (input.mode == WindowMode::FollowMouse) {
    if (!input.hasCursor) {
      return result;
    }

    int w = qMax(input.currentRect.width(), input.minWidth);
    int h = qMax(input.currentRect.height(), input.minHeight);
    w = qMin(w, avail.width());
    h = qMin(h, avail.height());

    int x = input.cursorPos.x() + input.cursorOffset.x();
    int y = input.cursorPos.y() + input.cursorOffset.y();

    // 若右侧或下侧超出工作区，优先翻转至光标另一侧
    if (x + w > availRight) {
      x = input.cursorPos.x() - input.cursorOffset.x() - w;
    }
    if (y + h > availBottom) {
      y = input.cursorPos.y() - input.cursorOffset.y() - h;
    }

    x = qBound(avail.left(), x, qMax(avail.left(), availRight - w));
    y = qBound(avail.top(), y, qMax(avail.top(), availBottom - h));

    result.shouldMove = true;
    result.targetRect = QRect(x, y, w, h);
    return result;
  }

  if (input.mode == WindowMode::DockLeft ||
      input.mode == WindowMode::DockRight) {
    if (!input.anchorRect.isValid()) {
      return result;
    }

    const int w =
        qBound(input.minWidth, input.currentRect.width(),
               qMax(input.minWidth, avail.width()));
    const int clampedW = qMin(w, avail.width());
    const int h = qBound(qMin(input.minHeight, avail.height()),
                         input.anchorRect.height, avail.height());

    const int leftX = input.anchorRect.x - clampedW;
    const int rightX = input.anchorRect.x + input.anchorRect.width;

    int x = leftX;
    if (input.mode == WindowMode::DockLeft) {
      if (leftX < avail.left() && rightX + clampedW <= availRight) {
        x = rightX;
      }
    } else {
      x = rightX;
      if (rightX + clampedW > availRight && leftX >= avail.left()) {
        x = leftX;
      }
    }

    x = qBound(avail.left(), x, qMax(avail.left(), availRight - clampedW));
    const int y = qBound(avail.top(), input.anchorRect.y,
                         qMax(avail.top(), availBottom - h));

    result.shouldMove = true;
    result.targetRect = QRect(x, y, clampedW, h);
    return result;
  }

  return result;
}

bool WindowPlacement::isWaylandPlatform(const QString &platformName) {
  return platformName.contains(QStringLiteral("wayland"), Qt::CaseInsensitive);
}

} // namespace mttranslate
