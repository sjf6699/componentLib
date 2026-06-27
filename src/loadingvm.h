#ifndef LOADINGVM_H
#define LOADINGVM_H

#include <QObject>
#include <QString>

#include "loading_global.h"

namespace ais {
namespace loading {

/**
 * @brief C++ <-> QML 桥接单例。只 emit 信号，不含业务逻辑。
 *
 * QML 侧通过 context property / singleton 引用 "LoadingVm"，
 * GlobalLoading.qml 用 Connections 监听其 request* 信号。
 * C++ 侧通过 LoadingVm::instance() 调用（LoadingGuard 内部使用）。
 */
class LOADING_KIT_EXPORT LoadingVm : public QObject
{
    Q_OBJECT
public:
    static LoadingVm *instance();

    // Q_INVOKABLE 供 QML 直接调用（范式三：QML 手动控制）
    Q_INVOKABLE void show(const QString &key = QString(), const QString &msg = QString());
    Q_INVOKABLE void hide(const QString &key = QString());
    Q_INVOKABLE void updateMessage(const QString &key = QString(), const QString &msg = QString());
    Q_INVOKABLE void reset();

signals:
    void requestShow(QString key, QString msg);
    void requestHide(QString key);
    void requestUpdateMessage(QString key, QString msg);
    void requestReset();

private:
    LoadingVm(QObject *parent = nullptr);
    static LoadingVm *m_instance;
};

}  // namespace loading
}  // namespace ais

#endif  // LOADINGVM_H
