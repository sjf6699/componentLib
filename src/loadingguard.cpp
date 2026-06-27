#include "loadingguard.h"

#include <atomic>

#include "loadingvm.h"

namespace ais {
namespace loading {

std::atomic<int> LoadingGuard::s_counter{0};

LoadingGuard::LoadingGuard(const QString &message, int /*startDelay*/)
    : m_key(QStringLiteral("guard_%1").arg(s_counter.fetch_add(1)))
{
    LoadingVm::instance()->show(m_key, message);
}

LoadingGuard::~LoadingGuard()
{
    hide();
}

void LoadingGuard::updateMessage(const QString &message)
{
    LoadingVm::instance()->updateMessage(m_key, message);
}

void LoadingGuard::hide()
{
    if (m_key.isEmpty())
        return;
    LoadingVm::instance()->hide(m_key);
    m_key.clear();
}

}  // namespace loading
}  // namespace ais
