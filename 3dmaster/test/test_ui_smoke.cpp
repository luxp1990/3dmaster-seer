#include <QApplication>
#include <QTimer>
#include <QDebug>
#include <QOffscreenSurface>
#include <QOpenGLContext>

int main(int argc, char* argv[]) {
    // Windows needs the native WGL backend even for an offscreen surface.
#ifdef Q_OS_WIN
    qputenv("QT_QPA_PLATFORM", "windows");
#else
    qputenv("QT_QPA_PLATFORM", "offscreen");
#endif

    QApplication app(argc, argv);

    QOffscreenSurface surface;
    surface.create();

    QOpenGLContext context;
    if (surface.isValid() && context.create() && context.makeCurrent(&surface)) {
        qDebug() << "[UI Smoke Test] OpenGL context bound on" << app.platformName();
        context.doneCurrent();
    } else {
        qCritical() << "[UI Smoke Test] Failed to create OpenGL context.";
        return 1;
    }

    // Verify it loads offscreen and shuts down cleanly
    QTimer::singleShot(1000, &app, &QApplication::quit);

    int exitCode = app.exec();
    qDebug() << "[UI Smoke Test] Shut down cleanly. Exit code:" << exitCode;
    return exitCode;
}
