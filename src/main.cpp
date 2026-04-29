#include <QApplication>
#include <QIcon>
#include <QLocale>
#include <QSettings>
#include <QTranslator>

#include "managers/crashreporter.h"
#include "ui/mainwindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    CrashReporter::install();
    QCoreApplication::setOrganizationName(QStringLiteral("InkFlow"));
    QCoreApplication::setApplicationName(QStringLiteral("InkFlow"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.9.0"));
    const QIcon appIcon(QStringLiteral(":/icon/app.ico"));
    app.setWindowIcon(appIcon);

    QTranslator translator;
    const QString locale = QLocale::system().name();
    const QString configuredLocale = QSettings().value(QStringLiteral("i18n/locale"), locale).toString();
    const QString fileName = QStringLiteral("inkflow_%1").arg(configuredLocale);
    if (translator.load(fileName, QStringLiteral(":/i18n")) ||
        translator.load(fileName, QApplication::applicationDirPath() + QStringLiteral("/translations"))) {
        app.installTranslator(&translator);
    }

    MainWindow w;
    w.setWindowIcon(appIcon);
    w.show();

    return app.exec();
}