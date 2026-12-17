#include "pdf_application.h"

#include <QFileOpenEvent>

PdfApplication::PdfApplication(int &argc, char **argv)
    : QApplication(argc, argv) {}

bool PdfApplication::event(QEvent *event) {
  if (event->type() == QEvent::FileOpen) {
    auto *openEvent = static_cast<QFileOpenEvent *>(event);
    const QString path = openEvent->file();
    if (!path.isEmpty()) {
      emit fileOpenRequested(path);
    }
    return true;
  }
  return QApplication::event(event);
}
