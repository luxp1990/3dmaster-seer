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
#include <QSemaphore>
#include <QThread>
#include <atomic>
#include <cstdio>
#include <QFile>
#include <thread>
#include "viewer_settings.h"
#include <QTemporaryDir>
#include <memory>

namespace {
void processFor(int milliseconds)
{
    QEventLoop loop;
    QTimer::singleShot(milliseconds, &loop, &QEventLoop::quit);
    loop.exec();
}

// Hold exactly one *real* parser on its first trace, even for the tiny fixture.
// No sleeps, scheduling guesses, or production-only test branches select the parser.
QSemaphore entered, releaseParser;
std::atomic<bool> holdNext{false}, released{false};
QtMessageHandler previousLog = nullptr;
void gatedLog(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    if (msg.contains("[3dmaster Worker]") && msg.contains("startLoading: m_filePath")
            && holdNext.exchange(false)) {
        entered.release();
        releaseParser.acquire();
        released.store(true);
    }
    if (previousLog) previousLog(type, ctx, msg);
    else fprintf(stderr, "%s\n", qPrintable(msg));
}

bool testHostSwitch(QPluginLoader& loader, ViewerPluginInterface& plugin, const QString& path)
{
    ViewOptionsPrivate data;
    data.path = path;
    data.dpr = 2;
    ViewOptions opts; opts.d_ptr = &data;
    auto* a = plugin.createViewer();
    std::unique_ptr<QWidget> first(a);
    holdNext.store(true);
    a->load(nullptr, &opts);
    if (!entered.tryAcquire(1, 3000)) {
        holdNext.store(false);
        releaseParser.release();
        qCritical() << "First parser did not reach gate";
        return false;
    }
    // Fail without hanging if destruction incorrectly joins the held worker.
    std::thread watchdog([] {
        for (int i = 0; i < 300 && !released.load(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        if (!released.load()) releaseParser.release();
    });
    QElapsedTimer elapsed; elapsed.start();
    first.reset();
    bool ok = elapsed.elapsed() < 1000 && !released.load();
    auto* b = plugin.createViewer();
    std::unique_ptr<QWidget> second(b);
    bool loaded = false;
    QObject::connect(b, &ViewerBase::sigCommand, b, [&](int cmd, const QVariant& v) {
        if (cmd == VCT_StateChange && v.toInt() == VCV_Loaded) loaded = true;
    });
    b->load(nullptr, &opts);
    elapsed.restart();
    while (!loaded && elapsed.elapsed() < 1500) processFor(10);
    ok &= loaded && !released.load();
    // Host's fixed rectangle and min/max are already in device pixels.
    ok &= b->getContentSize() == QSize(2000, 1360);
    opts.setProperty(ViewOptionsKeys::kKeySizeMin, QSize(1900, 1500));
    opts.setProperty(ViewOptionsKeys::kKeySizeMax, QSize(1950, 1600));
    ok &= b->getContentSize() == QSize(1950, 1500);
    opts.setProperty(ViewOptionsKeys::kKeySizeTarget, QSize(1280, 720));
    ok &= b->getContentSize() == QSize(1280, 720);
    second.reset();

    // With PreventUnloadHint disabled, only a joined worker is safe here.
    std::thread resume([] {
        std::this_thread::sleep_for(std::chrono::milliseconds(80));
        releaseParser.release();
    });
    const bool unloaded = loader.unload();
    ok &= unloaded && released.load();
    resume.join();
    watchdog.join();
    if (!ok) qCritical() << "Host destruction/switch/sizing/unload regression" << loader.errorString();
    return ok;
}

bool testPreferences() {
    QTemporaryDir tmp;
    if (!tmp.isValid()) return false;
    const auto package = tmp.filePath("package.ini");
    const auto file = tmp.filePath("profile/3dmaster.ini");
    {
        QSettings old(package, QSettings::IniFormat);
        old.setValue("Navigation/Preset", 1);
        old.setValue("Language", "zh");
    }
    auto first = viewer_settings::resolve(file, {}, package);
    if (!first.error.isEmpty() || first.preset != 1 || first.language != "zh" ||
            !viewer_settings::savePreset(file, 2)) return false;
    // Replacing/deleting every installed runtime file must not erase the choice.
    if (!QFile::remove(package)) return false;
    if (viewer_settings::resolve(file, {}, package).preset != 2) return false;
    const QString invalid = QDir(file).filePath("invalid.ini");
    return !viewer_settings::resolve(invalid, {}, {}).error.isEmpty() &&
           !viewer_settings::savePreset(invalid, 0);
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
    loader.setLoadHints(QLibrary::LoadHints{});
    auto* plugin = qobject_cast<ViewerPluginInterface*>(loader.instance());
    if (!plugin) {
        qCritical() << "Could not load Seer plugin:" << loader.errorString();
        return 1;
    }

    const bool loaded = checkViewer(*plugin, args[2], false);
    const bool cancelled = checkViewer(*plugin, args[2], true);
    const bool settings = testPreferences();
    previousLog = qInstallMessageHandler(gatedLog);
    const bool switched = testHostSwitch(loader, *plugin, args[2]);
    qInstallMessageHandler(previousLog);
    return loaded && cancelled && switched && settings ? 0 : 1;
}
