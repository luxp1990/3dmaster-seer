#include "seer/viewerbase.h"

#include <QApplication>
#include <QElapsedTimer>
#include <QEventLoop>
#include <QKeyEvent>
#include <QList>
#include <QOpenGLWidget>
#include <QPluginLoader>
#include <QStandardPaths>
#include <QTimer>
#include <memory>

namespace {
void processFor(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

bool checkViewer(ViewerPluginInterface& plugin, const QString& fixture, bool cancel)
{
    ViewOptionsPrivate data;
    data.path = fixture;
    data.suffix = QStringLiteral("stl");
    data.theme = 0;
    ViewOptions opts;
    opts.d_ptr = &data;

    auto* viewer = plugin.createViewer();
    if (!viewer) {
        qCritical() << "Could not create a Seer viewer";
        return false;
    }
    QList<int> states;
    std::unique_ptr<QWidget> owner(viewer);
    QObject::connect(viewer, &ViewerBase::sigCommand, viewer,
        [&states](int command, const QVariant& value) {
            if (command == VCT_StateChange && value.toInt() != VCV_Loading) {
                states.append(value.toInt());
            }
        });
    viewer->load(nullptr, &opts);

    auto* view = viewer->findChild<QOpenGLWidget*>();
    if (!view) {
        qCritical() << "Could not locate the plugin viewport";
        return false;
    }
    auto escape = [view]() {
        QKeyEvent event(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
        QApplication::sendEvent(view, &event);
    };

    if (cancel) {
        // No GUI events are pumped between load and Esc: any queued worker
        // completion must not override the cancellation.
        escape();
        processFor(150);
        if (states == QList<int>{VCV_Error}) return true;
        qCritical() << "Esc during load must end Loading exactly once:" << states;
        return false;
    }

    QElapsedTimer timeout;
    timeout.start();
    while (states.isEmpty() && timeout.elapsed() < 8000) {
        processFor(10);
    }
    escape();
    processFor(150);
    if (states == QList<int>{VCV_Loaded}) {
        states.clear();
        data.path = fixture + QStringLiteral(".missing.stl");
        viewer->load(nullptr, &opts);
        data.path = fixture;
        viewer->load(nullptr, &opts);
        processFor(300);
        if (states == QList<int>{VCV_Loaded}) return true;
        qCritical() << "A stale B result replaced cached A:" << states;
        return false;
    }
    qCritical() << "A valid preview must load and stay loaded after Esc:" << states;
    return false;
}
} // namespace

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);
    const auto args = app.arguments();
    if (args.size() != 3) return 2;

    QPluginLoader loader(args[1]);
    auto* plugin = qobject_cast<ViewerPluginInterface*>(loader.instance());
    if (!plugin) {
        qCritical() << "Could not load Seer plugin:" << loader.errorString();
        return 1;
    }

    const bool loaded = checkViewer(*plugin, args[2], false);
    const bool cancelled = checkViewer(*plugin, args[2], true);
    return loaded && cancelled ? 0 : 1;
}
