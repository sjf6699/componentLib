#ifndef LOADINGGUARD_H
#define LOADINGGUARD_H

#include <atomic>
#include <QString>

#include "loading_global.h"

namespace ais {
namespace loading {

class LoadingVm;

/**
 * @brief RAII 风格的 Loading 管理类。
 *
 * 构造时调 LoadingVm::show(唯一key, msg)，析构时调 hide(同一key)。
 * 每个 guard 持有自增唯一 key，只有自己能 hide，避免并发 loading 互相误关。
 *
 * 用法一（局部，阻塞取值场景）:
 *   void foo() {
 *       LoadingGuard guard("处理中");
 *       heavyWork();
 *   }  // 自动 hide
 *
 * 用法二（shared_ptr，跨异步边界场景）:
 *   auto guard = std::make_shared<LoadingGuard>("导入中");
 *   AsyncTaskRunner<void>::run(task, [guard](auto&){ ... });
 *   // guard 在回调里 release 或析构时 hide
 */
class LOADING_KIT_EXPORT LoadingGuard
{
public:
    explicit LoadingGuard(const QString &message = QString(), int startDelay = 0);
    ~LoadingGuard();

    LoadingGuard(const LoadingGuard &) = delete;
    LoadingGuard &operator=(const LoadingGuard &) = delete;
    LoadingGuard(LoadingGuard &&) = delete;
    LoadingGuard &operator=(LoadingGuard &&) = delete;

    void updateMessage(const QString &message);
    void hide();

private:
    QString m_key;
    static std::atomic<int> s_counter;
};

}  // namespace loading
}  // namespace ais

#endif  // LOADINGGUARD_H
