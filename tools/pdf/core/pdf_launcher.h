#pragma once

#include <QObject>
#include <QString>

/**
 * 跨平台外部独立窗口启动器：从 MTProxima 拉起独立的 MTPdf 进程。
 */
class PdfLauncher : public QObject {
  Q_OBJECT
  Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
  explicit PdfLauncher(QString fallbackExecutable = {},
                       QObject *parent = nullptr);

  [[nodiscard]] QString lastError() const;
  Q_INVOKABLE bool openFile(const QString &filePath);

signals:
  void lastErrorChanged();

private:
  [[nodiscard]] QString resolveExecutable() const;
  void setLastError(const QString &message);

  QString m_fallbackExecutable;
  QString m_lastError;
};
