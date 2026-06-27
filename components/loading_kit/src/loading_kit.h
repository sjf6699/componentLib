#ifndef LOADING_KIT_H
#define LOADING_KIT_H

/**
 * @brief LoadingKit —— 可复用 Qt Loading 组件库
 *
 * 统一 umbrella header，业务侧 #include "loading_kit.h" 即可使用全套。
 *
 * 组成：
 *   - LoadingVm        C++ <-> QML 信号桥接单例
 *   - LoadingGuard     RAII 自动管理 show/hide（唯一 key）
 *   - AsyncTaskRunner  QtConcurrent + 线程池，三范式
 *
 * QML 控件 GlobalLoading.qml 通过 qrc:/loading_kit/GlobalLoading.qml 加载。
 */

#include "loadingvm.h"
#include "loadingguard.h"
#include "asynctaskhelper.h"

#endif  // LOADING_KIT_H
