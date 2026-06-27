#include "loadingvm.h"

// Q_INIT_RESOURCE 必须在全局命名空间调用（生成的 qrc 符号在全局域）。
// 静态库里的 qrc 资源需强制注册，否则被链接器丢弃。
static void loadingkit_initResource()
{
    Q_INIT_RESOURCE(loadingkit);
}

namespace ais {
namespace loading {

LoadingVm *LoadingVm::m_instance = nullptr;

LoadingVm::LoadingVm(QObject *parent) : QObject(parent)
{
    m_instance = this;
}

LoadingVm *LoadingVm::instance()
{
    if (!m_instance) {
        loadingkit_initResource();
        m_instance = new LoadingVm();
    }
    return m_instance;
}

void LoadingVm::show(const QString &key, const QString &msg)
{
    emit requestShow(key, msg);
}

void LoadingVm::hide(const QString &key)
{
    emit requestHide(key);
}

void LoadingVm::updateMessage(const QString &key, const QString &msg)
{
    emit requestUpdateMessage(key, msg);
}

void LoadingVm::reset()
{
    emit requestReset();
}

}  // namespace loading
}  // namespace ais
