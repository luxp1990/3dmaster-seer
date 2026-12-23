#include "seer/viewerbase.h"
#include "master_viewer.h"
#include <QObject>
#include <QtPlugin>
#include <QThreadPool>

/**
 * @brief 3dmaster 顶级 Qt 插件类导出入口
 */
class MasterPlugin : public QObject, public ViewerPluginInterface {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID ViewerPluginInterface_iid FILE "../plugin.json")
    Q_INTERFACES(ViewerPluginInterface)

public:
    MasterPlugin() {
        m_parsers.setMaxThreadCount(2);
        qRegisterMetaType<ModelDataPtr>("ModelDataPtr");
    }
    ~MasterPlugin() override {
        // QPluginLoader destroys its factory before unmapping the library. Never
        // detach parser work, call terminate(), or rely on the host's unload hints.
        m_parsers.clear();
        m_parsers.waitForDone();
    }

    virtual ViewerBase* createViewer(QWidget* parent) override {
        return new MasterViewer(m_parsers, parent);
    }
private:
    QThreadPool m_parsers;  // per plugin instance, not the global pool
};

#include "plugin_entry.moc"
