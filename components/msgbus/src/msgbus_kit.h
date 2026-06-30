#ifndef MSGBUS_KIT_H
#define MSGBUS_KIT_H

/**
 * @brief MsgBus —— 单进程内基于字符串 topic 的发布/订阅 + 同步调用消息总线
 *
 * umbrella header,业务侧 #include "msgbus_kit.h" 即可使用全套。
 *
 * 组成:
 *   - Object      模块基类（订阅/发布/调用 + 内联 Dispatcher）
 *   - Bus         总线单例（注册/路由/分发编排）
 *   - Message     消息信封
 *   - Response    invoke 响应封装
 *
 * 典型用法:
 * @code
 *   class Camera : public Tool::Object {
 *       QString name() const override { return "Camera"; }
 *       MSG_INIT {
 *           MSG_BIND("camera/result", onResult);
 *           bindInvoke("camera/grab", [this](const QVariant& in){ return grab(in); });
 *       }
 *       void onResult(const QVariant& v) { ... }
 *   };
 *
 *   Camera cam; Vision vis;
 *   Tool::Bus::instance()->startup();
 *   vis.publish("camera/result", data);
 *   auto resp = vis.invoke("camera/grab", params, 3000);
 * @endcode
 */

#include "bus.h"
#include "message.h"
#include "object.h"

#endif // MSGBUS_KIT_H
