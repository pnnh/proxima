#pragma once

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

/**
 * 系统「打开」对话框：单选文件或目录（macOS 原生面板支持二者；其它平台回退为选文件）。
 */
class OpenTargetPicker : public QObject {
  Q_OBJECT
  QML_ELEMENT

public:
  explicit OpenTargetPicker(QObject *parent = nullptr);

  /** @return 本地绝对路径；取消则为空 */
  Q_INVOKABLE QString pick();
};
