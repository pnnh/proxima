#include "pdf_window_manager.h"

#include <QFileInfo>
#include <QMetaObject>
#include <QQmlComponent>
#include <QTimer>
#include <QUrl>

PdfWindowManager::PdfWindowManager(QObject *parent) : QObject(parent) {}

QQuickWindow *PdfWindowManager::createWindow() {
  QQmlComponent component(&m_engine,
                          QUrl(QStringLiteral("qrc:/qt/qml/MTPdfApp/PdfMainWindow.qml")));
  if (component.isError()) {
    qWarning("MTPdf failed to load PdfMainWindow.qml: %s",
             qPrintable(component.errorString()));
    return nullptr;
  }

  QObject *obj = component.create();
  auto *window = qobject_cast<QQuickWindow *>(obj);
  if (!window) {
    delete obj;
    return nullptr;
  }

  m_windows.append(window);
  connect(window, &QObject::destroyed, this, [this, window]() {
    m_windows.removeAll(window);
  });
  connect(window, &QQuickWindow::closing, this, [window]() {
    // 延迟销毁 QQuickWindow，避免在 closing 信号处理期间提前析构
    QTimer::singleShot(0, window, &QObject::deleteLater);
  });

  return window;
}

QQuickWindow *PdfWindowManager::findReusablePristineEmptyWindow() const {
  if (m_windows.size() != 1) {
    return nullptr;
  }
  QQuickWindow *only = m_windows.first();
  if (only && only->property("isEmptyPristine").toBool()) {
    return only;
  }
  return nullptr;
}

void PdfWindowManager::openEmptyWindow() {
  createWindow();
}

QQmlApplicationEngine *PdfWindowManager::engine() { return &m_engine; }

void PdfWindowManager::openFileInWindow(const QString &rawPath) {
  QQuickWindow *target = findReusablePristineEmptyWindow();
  if (!target) {
    target = createWindow();
  }
  if (!target) {
    return;
  }

  const QFileInfo info(rawPath);
  if (!info.exists() || !info.isFile()) {
    const QString msg = tr("找不到指定的 PDF 文件：%1").arg(rawPath);
    QMetaObject::invokeMethod(target, "showError", Q_ARG(QVariant, msg));
    return;
  }
  if (!info.isReadable()) {
    const QString msg = tr("没有权限读取 PDF 文件：%1").arg(rawPath);
    QMetaObject::invokeMethod(target, "showError", Q_ARG(QVariant, msg));
    return;
  }

  const QUrl fileUrl = QUrl::fromLocalFile(info.absoluteFilePath());
  QMetaObject::invokeMethod(target, "openFileUrl", Q_ARG(QVariant, fileUrl),
                            Q_ARG(QVariant, info.fileName()));
}
