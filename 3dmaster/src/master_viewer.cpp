#include "master_viewer.h"
#include "i18n.h"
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

static QString getSettingsFilePath() {
#ifdef _WIN32
    HMODULE hMod = nullptr;
    if (::GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&getSettingsFilePath),
            &hMod) && hMod != nullptr) {
        wchar_t buf[1024] = {};
        DWORD len = ::GetModuleFileNameW(hMod, buf, 1024);
        if (len > 0 && len < 1024) {
            QString dllDir = QFileInfo(QString::fromWCharArray(buf, static_cast<int>(len))).absolutePath();
            QString dllIni = QDir(dllDir).filePath("3dmaster.ini");
            if (QFileInfo::exists(dllIni)) {
                return dllIni;
            }
        }
    }
#endif
    QString appDataDir = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(appDataDir);
    return QDir(appDataDir).filePath("3dmaster.ini");
}

static void traceLog(const QString& msg) {
    qDebug() << "[3dmaster Viewer]" << msg;
    const QString logPath = QDir(QDir::tempPath()).filePath("3dmaster.log");
    QFile f(logPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&f);
        out << QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz") << " [Viewer] " << msg << "\n";
    }
}

MasterViewer::MasterViewer(QWidget* parent) : ViewerBase(parent) {
    qRegisterMetaType<ModelDataPtr>("ModelDataPtr");
    traceLog("MasterViewer created");
}

MasterViewer::~MasterViewer() {
    traceLog("~MasterViewer destroyed");
    // Destruction is the one path that still waits (bounded, 5 s): the
    // host may unload this DLL right after, so give the parser its full
    // grace period to unwind before detaching.
    cancelPendingLoad(true);
}

QSize MasterViewer::getContentSize() const {
    if (options()) {
        return options()->dpr() * QSize(1000, 680);
    }
    return QSize(1000, 680);
}

void MasterViewer::loadImpl(QBoxLayout* lay_content, QHBoxLayout* lay_ctrlbar) {
    Q_UNUSED(lay_ctrlbar);
    traceLog("loadImpl called");
    master_i18n::initLanguage(getSettingsFilePath(), QString(), true);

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
        connect(m_sidebar, &MasterSidebar::sigNavigationPresetChanged, this, [this](MasterWidget::NavigationPreset preset) {
            if (m_widget) {
                m_widget->setNavigationPreset(preset);
            }
            QSettings settings(getSettingsFilePath(), QSettings::IniFormat);
            settings.setValue("Navigation/Preset", static_cast<int>(preset));
            settings.sync();
        });

        // 读取持久化交互手感配置 (默认西门子 UG NX)
        QSettings settings(getSettingsFilePath(), QSettings::IniFormat);
        int savedPresetInt = settings.value("Navigation/Preset", static_cast<int>(MasterWidget::NavigationPreset::UG_NX)).toInt();
        auto savedPreset = static_cast<MasterWidget::NavigationPreset>(savedPresetInt);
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

    if (m_currentLoadingPath == filePath && m_workerThread && m_workerThread->isRunning()) {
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

    // 线程生命周期管理：不设 parent 为 this，由 finished 信号安全触发 deleteLater
    m_workerThread = new QThread();
    m_worker = new ModelLoaderWorker(filePath);
    m_worker->moveToThread(m_workerThread);

    connect(m_workerThread, &QThread::started, m_worker, &ModelLoaderWorker::startLoading);

    connect(m_worker, &ModelLoaderWorker::sigProgress, this, [this, currentReqId](int pct, const QString& status) {
        if (currentReqId != m_loadRequestId) return;
        if (m_widget) {
            m_widget->setLoading(true, QString("%1 (%2%)").arg(status).arg(pct));
        }
    });

    connect(m_worker, &ModelLoaderWorker::sigFinished, this, [this, currentReqId](ModelDataPtr model) {
        if (currentReqId != m_loadRequestId) return;
        onModelLoaded(model);
    });

    connect(m_worker, &ModelLoaderWorker::sigFailed, this, [this, currentReqId](const QString& err) {
        if (currentReqId != m_loadRequestId) return;
        onModelLoadFailed(err);
    });

    // 线程安全退出与对象析构
    connect(m_worker, &ModelLoaderWorker::sigFinished, m_workerThread, &QThread::quit);
    connect(m_worker, &ModelLoaderWorker::sigFailed, m_workerThread, &QThread::quit);
    connect(m_workerThread, &QThread::finished, m_worker, &QObject::deleteLater);
    connect(m_workerThread, &QThread::finished, m_workerThread, &QObject::deleteLater);

    m_workerThread->start();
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

void MasterViewer::cancelPendingLoad(bool waitForUnload) {
    m_currentLoadingPath.clear();
    ++m_loadRequestId; // 使旧请求的回调栅栏全部失效，杜绝任何迟到回调
    if (m_worker) {
        m_worker->disconnect(this); // 立即切断旧 worker 与本窗口的所有信号连接
        m_worker->requestCancel();  // 触发原子标记与 OcctCancelIndicator 中断
    }
    if (QThread* th = m_workerThread) {
        th->requestInterruption();
        if (th->isRunning()) {
            th->quit();
            // GUI 线程只等一小段宽限期：响应取消的解析器通常在这段时间内
            // 退出，避免新旧两个解析器并发碰 OCCT；不响应取消的解析器则
            // 脱离（结果已被 requestId 栅栏丢弃，线程 finished 后自回收），
            // 不再让快速切换/切回缓存预览把 GUI 最多冻结 5 秒。只有析构
            // 路径（宿主可能随即卸载 DLL）才等满 5000ms，冻结有界。
            const int graceMs = waitForUnload ? 5000 : 250;
            if (!th->wait(graceMs)) {
                traceLog(QString("cancelPendingLoad: parser did not stop within %1 ms, detaching thread").arg(graceMs));
                m_worker.clear();
                m_workerThread.clear();
            }
        }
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
