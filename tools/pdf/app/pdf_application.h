#pragma once

#include <QApplication>
#include <QString>

/**
 * 独立 MTPdf 应用入口 QApplication 子类，负责拦截 macOS Finder 的 FileOpen 事件。
 */
class PdfApplication : public QApplication {
  Q_OBJECT

public:
  PdfApplication(int &argc, char **argv);

signals:
  void fileOpenRequested(const QString &filePath);

protected:
  bool event(QEvent *event) override;
};
