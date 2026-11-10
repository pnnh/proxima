#include "open_target_picker.h"

#ifndef Q_OS_MACOS
#include <QFileDialog>
#endif

OpenTargetPicker::OpenTargetPicker(QObject *parent) : QObject(parent) {}

#ifndef Q_OS_MACOS
QString OpenTargetPicker::pick() {
  QFileDialog dialog(nullptr, tr("打开"));
  dialog.setFileMode(QFileDialog::ExistingFile);
  dialog.setAcceptMode(QFileDialog::AcceptOpen);
  dialog.setOption(QFileDialog::ReadOnly, true);
  if (dialog.exec() != QDialog::Accepted) {
    return {};
  }
  const auto files = dialog.selectedFiles();
  return files.isEmpty() ? QString() : files.first();
}
#endif
