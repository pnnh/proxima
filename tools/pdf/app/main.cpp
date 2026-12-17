#include "pdf_application.h"
#include "pdf_window_manager.h"

#include <QCommandLineParser>
#include <QtQml/qqmlextensionplugin.h>

Q_IMPORT_QML_PLUGIN(MTPdfPlugin)

int main(int argc, char *argv[]) {
  PdfApplication app(argc, argv);
  app.setApplicationName(QStringLiteral("MTPdf"));
  app.setApplicationDisplayName(QStringLiteral("MTPdf"));
  app.setApplicationVersion(QStringLiteral("0.1.0"));

  QCommandLineParser parser;
  parser.setApplicationDescription(QStringLiteral("轻量级 PDF 阅读器"));
  parser.addHelpOption();
  parser.addVersionOption();
  parser.addPositionalArgument(QStringLiteral("files"),
                               QStringLiteral("要打开的本地 PDF 文件路径"),
                               QStringLiteral("[files...]"));
  parser.process(app);

  PdfWindowManager windowManager;
  QObject::connect(&app, &PdfApplication::fileOpenRequested, &windowManager,
                   &PdfWindowManager::openFileInWindow);

  const QStringList args = parser.positionalArguments();
  if (args.isEmpty()) {
    windowManager.openEmptyWindow();
  } else {
    for (const QString &filePath : args) {
      windowManager.openFileInWindow(filePath);
    }
  }

  return app.exec();
}
