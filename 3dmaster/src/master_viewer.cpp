#include "master_viewer.h"
#include "i18n.h"
#include "viewer_settings.h"
#include <QThreadPool>
#include <QMutexLocker>
#include <QScopeGuard>
#include <QHBoxLayout>
#include <QDebug>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QDateTime>
#include <QSettings>
#include <QStandardPaths>
#include <QFileInfo>
#ifdef _WIN32
#include <windows.h>
#endif

// All receiver/worker handoffs are serialized. The pool owns each submitted job
// until run() returns; the short-lived viewer owns only a cancellation handle.
struct ViewerLoad {
    QMutex lock;
    MasterViewer *receiver = nullptr;    // valid until cleared by GUI thread
    ModelLoaderWorker *worker = nullptr; // stack object, valid while lock is held
};

static void traceLog(const QString& msg) {
    qDebug() << "[3dmaster Viewer]" << msg;
    const QString logPath = QDir(QDir::tempPath()).filePath("3dmaster.log");
    QFile f(logPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&f);
        out << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz") << " [Viewer] " << msg << "\n";
    }
}

MasterViewer::MasterViewer(QThreadPool& pool, QWidget* parent) : ViewerBase(parent), m_pool(pool) {
    qRegisterMetaType<ModelDataPtr>("ModelDataPtr");
    traceLog("MasterViewer created");
}

MasterViewer::~MasterViewer() {
    traceLog("~MasterViewer destroyed");
    cancelPendingLoad();
}

QSize MasterViewer::getContentSize() const {
    const QSize preferred(1000, 680);
    const auto* opts = options();
    if (!opts) return preferred;
    const QSize target = opts->property(ViewOptionsKeys::kKeySizeTarget).toSize();
    if (!target.isEmpty()) return target; // already in device pixels
    const auto scale = opts->dpr();
    QSize size = preferred * (qIsFinite(scale) && scale > 0 ? scale : 1.);
    const auto minimum = opts->property(ViewOptionsKeys::kKeySizeMin).toSize();
    const auto maximum = opts->property(ViewOptionsKeys::kKeySizeMax).toSize();
    if (!minimum.isEmpty()) size = size.expandedTo(minimum);
    if (!maximum.isEmpty()) size = size.boundedTo(maximum);
    return size;
}

void MasterViewer::loadImpl(QBoxLayout* lay_content, QHBoxLayout* lay_ctrlbar) {
    Q_UNUSED(lay_ctrlbar);
    traceLog("loadImpl called");
    const auto settings = viewer_settings::resolve();
    if (!settings.error.isEmpty()) traceLog(settings.error);
    master_i18n::initLanguage({}, settings.language, true);

    if (m_widget && m_sidebar) {
        traceLog("loadImpl: UI layout already initialized, skipping duplicate layout rebuild");
    } else {
        if (!m_widget) {
            m_widget = new MasterWidget(this);
        }
        if (!m_sidebar) {
            m_sidebar = new MasterSidebar(this);
        }

        auto containerLayout = new QHBoxLayout();
        containerLayout->setContentsMargins(0, 0, 0, 0);
        containerLayout->setSpacing(0);
        containerLayout->addWidget(m_widget, 1);
        containerLayout->addWidget(m_sidebar, 0);

        if (lay_content) {
            lay_content->addLayout(containerLayout);
        }

        // 信号槽连接：侧边栏控制视口
        connect(m_sidebar, &MasterSidebar::sigCameraPreset, m_widget, &MasterWidget::switchCamera);
        connect(m_sidebar, &MasterSidebar::sigFitViewRequested, m_widget, &MasterWidget::fitView);
        connect(m_sidebar, &MasterSidebar::sigShadingModeChanged, m_widget, &MasterWidget::setShadingMode);
        connect(m_sidebar, &MasterSidebar::sigShowGrid, m_widget, &MasterWidget::setShowGrid);
        connect(m_sidebar, &MasterSidebar::sigShowAxis, m_widget, &MasterWidget::setShowAxis);
        connect(m_sidebar, &MasterSidebar::sigShowWireframe, m_widget, &MasterWidget::setShowWireframe);
        connect(m_sidebar, &MasterSidebar::sigShowFeatureEdges, m_widget, &MasterWidget::setShowFeatureEdges);
        connect(m_sidebar, &MasterSidebar::sigShowBoundingBox, m_widget, &MasterWidget::setShowBoundingBox);
        connect(m_sidebar, &MasterSidebar::sigOrthographic, m_widget, &MasterWidget::setOrthographic);

        // 动态剖切截面信号
        connect(m_sidebar, &MasterSidebar::sigSectionEnabled, m_widget, &MasterWidget::setSectionEnabled);
        connect(m_sidebar, &MasterSidebar::sigSectionAxisChanged, m_widget, &MasterWidget::setSectionAxis);
        connect(m_sidebar, &MasterSidebar::sigSectionDepthChanged, m_widget, &MasterWidget::setSectionDepth);

        // 零件装配体独立显隐联动
        connect(m_sidebar, &MasterSidebar::sigPartVisibleChanged, m_widget, &MasterWidget::setPartVisible);
        connect(m_sidebar, &MasterSidebar::sigAllPartsVisibleChanged, m_widget, &MasterWidget::setAllPartsVisible);

        // 交互操作手感模式持久化 (3dmaster.ini)
        connect(m_sidebar, &MasterSidebar::sigNavigationPresetChanged, this, [this, file = settings.file](MasterWidget::NavigationPreset preset) {
            if (m_widget) {
                m_widget->setNavigationPreset(preset);
            }
            if (!viewer_settings::savePreset(file, static_cast<int>(preset))) {
                const auto message = master_i18n::tr("当前预览已应用，但导航设置未能保存。",
                                                     "Applied to this preview, but navigation settings could not be saved.");
                traceLog(message + " " + file);
                emit sigCommand(VCT_ShowToastMsg, message);
            }
        });

        auto savedPreset = static_cast<MasterWidget::NavigationPreset>(settings.preset);
        m_sidebar->setNavigationPreset(savedPreset);
        m_widget->setNavigationPreset(savedPreset);

        connect(m_widget, &MasterWidget::sigCancelRequested, this, &MasterViewer::onCancelRequested);
    }

    // 主题与高分屏自适应
    if (options()) {
        updateTheme(options()->theme());
        updateDPR(options()->dpr());
    }

    // 官方契约：唯一合法的路径获取来源是 options()->path()，直接在此启动异步加载
    QString targetPath;
    if (options()) {
        targetPath = options()->path();
    }
    traceLog(QString("loadImpl targetPath = '%1'").arg(targetPath));

    if (targetPath.isEmpty()) {
        m_widget->setErrorMessage(master_i18n::tr("无法获取待预览的文件路径 (options->path() 为空)",
                                                  "Unable to get file path for preview (options->path() is empty)"));
        emit sigCommand(VCT_StateChange, VCV_Error);
        return;
    }

    startAsyncLoad(targetPath);
}

void MasterViewer::startAsyncLoad(const QString& filePath) {
    traceLog(QString("startAsyncLoad entered: '%1'").arg(filePath));

    // 如果该模型文件已经成功载入并处于当前激活展示状态，坚决不重新加载
    if (m_model && m_loadedPath == filePath) {
        // Returning to A while B loads must invalidate even queued B callbacks.
        if (!m_currentLoadingPath.isEmpty()) cancelPendingLoad();
        traceLog("startAsyncLoad: File ALREADY LOADED and active, ignoring redundant load request");
        if (m_widget) {
            m_widget->setLoading(false);
        }
        // 关键补发：由于 Seer 每次调用 load() 都会先将宿主状态置为 Loading，去重命中时必须补发 Loaded！
        emit sigCommand(VCT_StateChange, VCV_Loaded);
        return;
    }

    if (m_currentLoadingPath == filePath && m_load) {
        traceLog("startAsyncLoad: Already loading this file, skipping duplicate");
        return;
    }

    cancelPendingLoad(); // 中止旧任务并断开旧信号

    m_currentLoadingPath = filePath;
    const uint64_t currentReqId = ++m_loadRequestId;

    if (!m_widget) {
        m_widget = new MasterWidget(this);
    }

    m_widget->setLoading(true, master_i18n::tr("正在准备后台解析线程...", "Preparing background parsing thread..."));
    // 触发官方状态变更：Loading 中
    emit sigCommand(VCT_StateChange, VCV_Loading);

    auto job = std::make_shared<ViewerLoad>();
    job->receiver = this;
    m_load = job;
    m_pool.start([job, filePath, currentReqId]() {
        ModelLoaderWorker worker(filePath);
        {
            QMutexLocker guard(&job->lock);
            auto* viewer = job->receiver;
            if (!viewer) return; // cancelled while in the pool queue
            job->worker = &worker;
            // Context-bound queued calls are removed when the receiver dies;
            // the generation guard also rejects stale calls on a living viewer.
            connect(&worker, &ModelLoaderWorker::sigProgress, viewer,
                [viewer, currentReqId](int pct, const QString& msg) {
                    if (currentReqId == viewer->m_loadRequestId && viewer->m_widget)
                        viewer->m_widget->setLoading(true, QString("%1 (%2%)").arg(msg).arg(pct));
                }, Qt::QueuedConnection);
            connect(&worker, &ModelLoaderWorker::sigFinished, viewer,
                [viewer, currentReqId](ModelDataPtr model) {
                    if (currentReqId == viewer->m_loadRequestId) viewer->onModelLoaded(model);
                }, Qt::QueuedConnection);
            connect(&worker, &ModelLoaderWorker::sigFailed, viewer,
                [viewer, currentReqId](const QString& error) {
                    if (currentReqId == viewer->m_loadRequestId) viewer->onModelLoadFailed(error);
                }, Qt::QueuedConnection);
        }
        // Unpublish the worker before its C++ destructor, including on unwind.
        const auto unpublish = qScopeGuard([&] {
            QMutexLocker guard(&job->lock);
            job->worker = nullptr;
        });
        worker.startLoading();
    });
}

void MasterViewer::onModelLoaded(ModelDataPtr model) {
    traceLog("onModelLoaded CALLED! Emitting sigCommand(VCT_StateChange, VCV_Loaded)...");
    m_model = model;
    m_loadedPath = m_currentLoadingPath;
    m_currentLoadingPath.clear();

    if (m_widget) {
        m_widget->setModel(model);
        m_widget->setLoading(false);
    }
    if (m_sidebar) {
        m_sidebar->updateModelStats(model);
    }

    // 官方契约：通知宿主 Seer 加载完毕 (VCV_Loaded)
    emit sigCommand(VCT_StateChange, VCV_Loaded);
    traceLog("sigCommand(VCT_StateChange, VCV_Loaded) EMITTED!");
}

void MasterViewer::onModelLoadFailed(const QString& err) {
    traceLog("onModelLoadFailed CALLED with err: " + err);
    m_model.reset();
    m_loadedPath.clear();
    m_currentLoadingPath.clear();

    if (m_widget) {
        m_widget->setModel(nullptr);
        m_widget->setErrorMessage(err);
    }
    if (m_sidebar) {
        m_sidebar->updateModelStats(nullptr);
    }

    // 官方契约：通知宿主 Seer 加载失败 (VCV_Error)
    emit sigCommand(VCT_StateChange, VCV_Error);
    traceLog("sigCommand(VCT_StateChange, VCV_Error) EMITTED from failed handler!");
}

void MasterViewer::onCancelRequested() {
    // Esc after a completed preview is not a failed load.
    if (m_currentLoadingPath.isEmpty()) return;

    cancelPendingLoad();
    // Cancellation invalidates the worker's completion/failure signals, so
    // the viewer must notify Seer itself that Loading has ended.
    onModelLoadFailed(master_i18n::tr("加载已取消", "Loading cancelled"));
}

void MasterViewer::cancelPendingLoad() {
    ++m_loadRequestId;
    m_currentLoadingPath.clear();
    if (auto job = std::move(m_load)) {
        QMutexLocker guard(&job->lock);
        job->receiver = nullptr;
        if (job->worker) job->worker->requestCancel(); // atomic; no parser join here
    }
}

void MasterViewer::updateDPR(qreal dpr) {
    if (m_sidebar) {
        m_sidebar->setFixedWidth(qRound(240 * dpr));
    }
    if (m_widget) {
        m_widget->update();
    }
}

void MasterViewer::updateTheme(int theme) {
    // 0: Light, 1: Dark
    bool isDark = (theme != 0);
    if (m_sidebar) {
        m_sidebar->setStyleSheet(isDark ? "background-color: #111827; color: #E5E7EB;"
                                        : "background-color: #F3F4F6; color: #1F2937;");
    }
}
