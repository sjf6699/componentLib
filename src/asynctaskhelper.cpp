#include "asynctaskhelper.h"

#include <QMutex>
#include <QMutexLocker>
#include <chrono>

namespace ais {
namespace loading {

QThreadPool *asyncTaskThreadPool()
{
    static QPointer<QThreadPool> theInstance;
    static QBasicMutex theMutex;

    const QMutexLocker locker(&theMutex);
    if (theInstance.isNull() && !QCoreApplication::closingDown()) {
        theInstance = new QThreadPool();
        theInstance->setMaxThreadCount(5);
    }
    return theInstance;
}

TimeGuard::TimeGuard(const char *name)
    : m_name(name)
    , m_start(std::chrono::high_resolution_clock::now())
{
}

TimeGuard::~TimeGuard()
{
    auto end = std::chrono::high_resolution_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - m_start).count();
    qDebug("%s cost: %lldms", m_name, static_cast<long long>(ms));
}

}  // namespace loading
}  // namespace ais
