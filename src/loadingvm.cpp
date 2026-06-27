#include "loadingvm.h"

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
