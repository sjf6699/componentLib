#ifndef DEMOVM_H
#define DEMOVM_H

#include <QObject>
#include <QString>

#include "translation_kit.h"

/**
 * @brief 演示 C++ 侧 trans() 调用路径。
 */
class DemoVm : public QObject
{
    Q_OBJECT
public:
    explicit DemoVm(QObject* parent = nullptr) : QObject(parent) {}

    /// C++ 路径:直接查表,可链式 arg() 填占位符
    Q_INVOKABLE QString cppTrans(const QString& key) const
    {
        return Tool::Trans::getInstance()->trans(key);
    }
};

#endif // DEMOVM_H
