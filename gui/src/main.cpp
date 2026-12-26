#include "backend.h"

#include <QFileInfo>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("REDDY SIM"));
    app.setOrganizationName(QStringLiteral("reddysim"));
    app.setDesktopFileName(QStringLiteral("reddysim"));
    app.setWindowIcon(QIcon(QStringLiteral(":/reddysim.svg")));

    QQuickStyle::setStyle(QStringLiteral("Material"));

    const auto args = app.arguments();
    Backend backend(args.size() < 2);

    // Optional CLI argument: open a directory or .v/.sv/.vcd file directly in the GUI
    if (args.size() >= 2) {
        QFileInfo fi(args[1]);
        if (fi.isDir()) {
            backend.openWorkspace(fi.absoluteFilePath());
        } else if (fi.isFile()) {
            backend.openWorkspace(fi.absolutePath());
            backend.selectFile(fi.absoluteFilePath());
            backend.runWaveAction();
        }
    }

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("backend"), &backend);
    engine.load(QUrl(QStringLiteral("qrc:/Main.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    // Support offscreen screenshot verification (for `omarchy agent look` / CI)
    const QString shotPath = qEnvironmentVariable("REDDYSIM_SCREENSHOT");
    if (!shotPath.isEmpty()) {
        auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        if (win) {
            QTimer::singleShot(900, &app, [win, shotPath, &app]() {
                QImage img = win->grabWindow();
                img.save(shotPath);
                app.quit();
            });
        }
    }

    return app.exec();
}
