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
        const QString action = qEnvironmentVariable("REDDYSIM_ACTION");
        const QString tabEnv = qEnvironmentVariable("REDDYSIM_TAB");
        const QString splitEnv = qEnvironmentVariable("REDDYSIM_SPLIT");
        const QString dialogEnv = qEnvironmentVariable("REDDYSIM_DIALOG");
        bool waitOk = false;
        int waitMs = qEnvironmentVariableIntValue("REDDYSIM_WAIT_MS", &waitOk);
        if (!waitOk || waitMs <= 0)
            waitMs = 900;

        QTimer::singleShot(150, &app, [&backend, action, tabEnv, splitEnv, dialogEnv]() {
            if (action == QLatin1String("synth")) backend.runSynth();
            else if (action == QLatin1String("lint")) backend.runLint();
            else if (action == QLatin1String("verify")) backend.runVerifyWave();
            else if (action == QLatin1String("tb")) backend.runTestbench();
            else if (action == QLatin1String("info")) backend.runInfo();

            if (!tabEnv.isEmpty()) {
                bool ok = false;
                int t = tabEnv.toInt(&ok);
                if (ok) backend.setActiveTab(t);
            }
            if (splitEnv == QLatin1String("1"))
                backend.setSplitView(true);
            if (dialogEnv == QLatin1String("new")) backend.setShowNewFile(true);
            else if (dialogEnv == QLatin1String("folder")) backend.setShowOpenFolder(true);
            else if (dialogEnv == QLatin1String("keys")) backend.setShowShortcuts(true);
        });

        auto *win = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        if (win) {
            QTimer::singleShot(waitMs, &app, [win, shotPath, &app]() {
                QImage img = win->grabWindow();
                img.save(shotPath);
                app.quit();
            });
        }
    }

    return app.exec();
}
