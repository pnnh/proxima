#pragma once

#include <QList>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QString>

/**
 * 管理 MTPdf 独立窗口实例，支持空状态冷启动、命令行传参与重复打开时新开独立窗口。
 */
class PdfWindowManager : public QObject {
  Q_OBJECT

public:
  explicit PdfWindowManager(QObject *parent = nullptr);

  void openEmptyWindow();
  void openFileInWindow(const QString &rawPath);
  [[nodiscard]] QQmlApplicationEngine *engine();

private:
  QQuickWindow *createWindow();
  QQuickWindow *findReusablePristineEmptyWindow() const;

  QQmlApplicationEngine m_engine;
  QList<QQuickWindow *> m_windows;
};
