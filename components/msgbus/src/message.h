#ifndef MSGBUS_MESSAGE_H
#define MSGBUS_MESSAGE_H

#include <QString>
#include <QVariant>

#include "msgbus_global.h"

namespace Tool {

/// invoke 调用返回状态。
enum class InvokeStatus {
    Ok,         ///< 成功，Response.value 有效
    NoHandler,  ///< 无处理者注册该 topic
    Timeout,    ///< 超时未响应（梯度2 跨线程启用）
};

/// invoke 同步调用的响应封装。
struct MSGBUS_EXPORT Response {
    InvokeStatus status = InvokeStatus::NoHandler;
    QVariant value;     ///< 成功时的返回值

    bool ok() const { return status == InvokeStatus::Ok; }
};

/// 消息信封。publish/invoke 投递时由框架构造。
struct Message {
    QString topic;      ///< 主题
    QString from;       ///< 发送者名字（Object::name()）
    QVariant payload;   ///< 载荷
    // 梯度2 预留：QVariant feedback; 用于跨线程 invoke 返回值回填
};

} // namespace Tool

#endif // MSGBUS_MESSAGE_H
