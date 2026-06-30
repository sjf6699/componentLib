#include "threads.h"

namespace Tool {

Threads* Threads::instance()
{
    static Threads inst;
    return &inst;
}

Threads::Threads()
{
    m_worker.setObjectName(QStringLiteral("msgbus-worker"));
    m_worker.start();   // QThread::run 默认 exec()，提供事件循环
}

Threads::~Threads()
{
    m_worker.quit();
    m_worker.wait();
}

QThread* Threads::workerThread()
{
    return &m_worker;
}

} // namespace Tool
