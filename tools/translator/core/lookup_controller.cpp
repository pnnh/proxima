#include "lookup_controller.h"

#include "translator_client.h"
#include "window_placement.h"

#include <QVariantMap>

namespace mttranslate {

LookupController::LookupController(TranslatorClient *client,
                                   bool globalPositioningSupported,
                                   QObject *parent)
    : QObject(parent), m_client(client),
      m_globalPositioningSupported(globalPositioningSupported) {
  if (m_client) {
    connect(m_client, &TranslatorClient::lookupFinished, this,
            &LookupController::onLookupFinished);
  }
}

QString LookupController::status() const {
  return lookupStatusToString(m_status);
}

QString LookupController::queryText() const { return m_queryText; }

QString LookupController::matchedWord() const { return m_matchedWord; }

QVariantList LookupController::entries() const { return m_entries; }

QString LookupController::errorDetail() const { return m_errorDetail; }

QString LookupController::mode() const { return windowModeToString(m_mode); }

WindowMode LookupController::windowMode() const { return m_mode; }

bool LookupController::globalPositioningSupported() const {
  return m_globalPositioningSupported;
}

bool LookupController::windowVisible() const { return m_windowVisible; }

void LookupController::setWindowVisible(bool visible) {
  if (m_windowVisible != visible) {
    m_windowVisible = visible;
    emit windowVisibleChanged();
  }
}

bool LookupController::isEffectiveQuery(const QString &text) {
  const QString trimmed = text.trimmed();
  if (trimmed.isEmpty()) {
    return false;
  }
  for (const QChar ch : trimmed) {
    if (!ch.isSpace() && !ch.isPunct()) {
      return true;
    }
  }
  return false;
}

quint64 LookupController::lookupWord(const QString &word) {
  const QString trimmed = word.trimmed();
  if (!isEffectiveQuery(trimmed) || !m_client) {
    return 0;
  }

  m_queryText = trimmed;
  m_matchedWord.clear();
  m_entries.clear();
  m_errorDetail.clear();
  m_status = LookupStatus::Loading;
  m_activeRequestId = m_client->lookupWord(trimmed);
  emit lookupChanged();
  return m_activeRequestId;
}

void LookupController::setMode(const QString &modeStr) {
  bool ok = false;
  const WindowMode target = windowModeFromString(modeStr, &ok);
  if (ok) {
    setWindowMode(target);
  }
}

void LookupController::setWindowMode(WindowMode mode) {
  if (m_mode != mode) {
    m_mode = mode;
    emit modeChanged();
  }
  emit placementRequested();
}

void LookupController::notifyUserDragged() {
  if (m_mode != WindowMode::Pinned) {
    m_mode = WindowMode::Pinned;
    emit modeChanged();
  }
}

QRect LookupController::computePlacement(const QRect &currentRect,
                                         const QRect &availableGeometry) const {
  PlacementInput input;
  input.mode = m_mode;
  input.currentRect = currentRect;
  input.cursorPos = m_cursorPos;
  input.hasCursor = m_hasCursor;
  input.anchorRect = m_anchorRect;
  input.availableGeometry = availableGeometry;
  input.globalPositioningSupported = m_globalPositioningSupported;

  const PlacementResult res = WindowPlacement::compute(input);
  return res.shouldMove ? res.targetRect : currentRect;
}

QPoint LookupController::placementReferencePoint() const {
  if (m_mode == WindowMode::FollowMouse && m_hasCursor) {
    return m_cursorPos;
  }
  if ((m_mode == WindowMode::DockLeft || m_mode == WindowMode::DockRight) &&
      m_anchorRect.isValid()) {
    return m_anchorRect.toRect().center();
  }
  return m_hasCursor ? m_cursorPos : QPoint();
}

quint64 LookupController::handleLookupCommand(const LookupCommand &cmd) {
  if (cmd.hasCursorPos) {
    m_cursorPos = cmd.cursorPos;
    m_hasCursor = true;
  }
  if (cmd.hasAnchor) {
    m_anchorRect = cmd.anchor;
  }

  const QString rawQuery =
      !cmd.word.trimmed().isEmpty() ? cmd.word.trimmed() : cmd.text.trimmed();
  if (!isEffectiveQuery(rawQuery) || !m_client) {
    return 0;
  }

  m_queryText = rawQuery;
  m_matchedWord.clear();
  m_entries.clear();
  m_errorDetail.clear();
  m_status = LookupStatus::Loading;

  if (!cmd.word.trimmed().isEmpty()) {
    m_activeRequestId = m_client->lookupWord(cmd.word.trimmed());
  } else {
    m_activeRequestId = m_client->lookupContext(
        cmd.text, cmd.hasCursorOffset ? cmd.cursorOffset : -1);
  }

  emit lookupChanged();
  if (cmd.show) {
    emit showRequested(false);
  } else {
    emit placementRequested();
  }
  return m_activeRequestId;
}

void LookupController::updateAnchor(const AnchorGeometry &anchor) {
  if (!anchor.isValid()) {
    return;
  }
  m_anchorRect = anchor;
  if (m_mode == WindowMode::DockLeft || m_mode == WindowMode::DockRight) {
    emit placementRequested();
  }
}

void LookupController::updateCursor(const QPoint &pos) {
  m_cursorPos = pos;
  m_hasCursor = true;
  if (m_mode == WindowMode::FollowMouse) {
    emit placementRequested();
  }
}

void LookupController::handleShowCommand(const ShowCommand &cmd) {
  if (cmd.hasCursorPos) {
    m_cursorPos = cmd.cursorPos;
    m_hasCursor = true;
  }
  if (cmd.hasAnchor) {
    m_anchorRect = cmd.anchor;
  }
  emit showRequested(cmd.activate);
}

void LookupController::handleHideCommand() { emit hideRequested(); }

void LookupController::onLookupFinished(const LookupResult &result) {
  if (result.requestId != m_activeRequestId) {
    return;
  }

  m_status = result.status;
  m_matchedWord = result.matchedWord;
  m_errorDetail = result.errorDetail;

  m_entries.clear();
  for (const LookupEntryView &entry : result.entries) {
    QVariantMap item;
    item.insert(QStringLiteral("headword"), entry.headword);
    item.insert(QStringLiteral("phonetic"), entry.phonetic);
    item.insert(QStringLiteral("definition"), entry.definition);
    item.insert(QStringLiteral("dictionary"), entry.dictionary);
    m_entries.append(item);
  }

  emit lookupChanged();
}

} // namespace mttranslate
