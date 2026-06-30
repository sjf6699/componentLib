# MsgBus

可复用的 Qt/C++ 单进程消息总线组件。基于字符串 topic 的 **发布/订阅 + 同步调用** 双语义，蒸馏自 axi_editor 的 `ais::qmsg`(msgframe) 设计，去掉跨进程/QoS/持久化，专注进程内模块解耦。支持同线程直调与跨线程投递。

## 组成

| 模块 | 文件 | 职责 |
|---|---|---|
| 模块基类 | `src/object.{h,cpp}` | `Tool::Object`（继承 QObject）；订阅/发布/调用 + 内联 Dispatcher；`MSG_INIT`/`MSG_BIND`/`MSG_BIND_INVOKE` 宏 |
| 总线单例 | `src/bus.{h,cpp}` | `Tool::Bus`；注册/路由/分发编排（内联 Router）；读写锁保护路由表 |
| 线程池 | `src/threads.{h,cpp}` | `Tool::Threads` + `ObjType`；worker 线程跑事件循环 |
| 消息信封 | `src/message.h` | `Message` / `Response` / `InvokeStatus` |
| umbrella | `src/msgbus_kit.h` | 业务侧 `#include "msgbus_kit.h"` 即可 |

## 功能特性

- **双语义**
  - notify：`publish(topic)` 一对多广播，无返回值
  - invoke：`invoke(topic, payload, timeoutMs)` 一对一请求-响应，阻塞等返回值
- **声明式订阅**：`MSG_INIT` 块内用 `MSG_BIND`/`MSG_BIND_INVOKE` 绑定，随 Object 生命周期自动注销（防野指针）
- **线程模型**：`ObjType::Gui`（主线程）/ `ObjType::Worker`（独立 worker 线程）；同线程直调，跨线程 `QMetaObject::invokeMethod` 投递
- **invoke 防死锁**：同线程直接调用，跨线程才走 `QEventLoop` + timeout；`shared_ptr`/`QPointer` 守卫避免超时后悬垂
- **invoke 一对一约束**：同一 topic 重复注册处理者会被拒绝并断言告警
- **线程安全路由表**：`QReadWriteLock` 保护订阅者/处理者表
- **可读 from**：`Message.from` 自动填 `Object::name()`，便于日志追溯

## 两种消息语义

| | notify | invoke |
|---|---|---|
| 绑定宏 | `MSG_BIND(topic, method)` | `MSG_BIND_INVOKE(topic, handler)` |
| handler 签名 | `void(const QVariant&)` | `QVariant(const QVariant&)` |
| 调用端 | `publish(topic, payload)` | `invoke(topic, payload, timeoutMs)` |
| 模式 | 一对多广播 | 一对一请求-响应 |
| 返回值 | 无 | `Response{status, value}` |
| 同步性 | 同线程同步 / 跨线程异步 | 同线程直调 / 跨线程阻塞等 |
| 类比 ROS 2 | Topic | Service |

> 同一 topic 只能是 notify 或 invoke 之一，勿混用。

## 使用

### 1. 定义模块（继承 Object，实现 name()，按需 MSG_INIT）

```cpp
#include "msgbus_kit.h"
using namespace Tool;

class Camera : public Object {
    Q_OBJECT
public:
    explicit Camera(ObjType t = ObjType::Gui, QObject* p = nullptr) : Object(t, p) {}
    QString name() const override { return QStringLiteral("Camera"); }

    MSG_INIT {
        MSG_BIND("cam/result", onResult);                  // notify
        MSG_BIND_INVOKE("cam/grab", onGrab);               // invoke（成员方法）
        // 或 lambda: MSG_BIND_INVOKE("cam/grab", [this](const QVariant& in){ return grab(in); });
    }

    void onResult(const QVariant& v) { /* 收到广播 */ }
    QVariant onGrab(const QVariant& in) { return QVariant(grab(in)); }
};
```

### 2. 启动 + 通信

```cpp
Camera cam(ObjType::Worker);   // worker 线程
Vision vis(ObjType::Gui);      // 主线程
Bus::instance()->startup();    // 触发各 init() 完成订阅

vis.publish("cam/result", imageData);              // 一对多广播
auto resp = vis.invoke("cam/grab", params, 3000);  // 跨线程同步调用
if (resp.ok()) use(resp.value);
```

### 3. 何时需要什么

| 类的角色 | 继承 Object | MSG_INIT | name() |
|---|---|---|---|
| 跟总线无关 | ❌ | ❌ | ❌ |
| 只发消息/调用别人 | ✅ | ❌ | ✅ |
| 要订阅消息 | ✅ | ✅ | ✅ |

`name()` 是纯虚，继承 Object 必须实现；`MSG_INIT` 仅在需要订阅时写。

## 构建

本组件是 ComponentLib 的一部分，由顶层 CMake 统一构建。

### 从仓库根目录
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 \
      -DCOMP_BUILD_MSGBUS=ON -DCOMP_BUILD_EXAMPLES=ON
cmake --build build -j$(nproc)
./build/components/msgbus/example/msgbus_demo   # 跨线程示例
```

### 组件目录自举构建
```bash
cd components/msgbus
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64
cmake --build build -j$(nproc)
./build/example/msgbus_demo
```

### 单测
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 -DCOMP_BUILD_TESTS=ON
cmake --build build -j$(nproc)
ctest --test-dir build -R msgbus --output-on-failure
```

## 集成到宿主项目

1. 链接 `msgbus` 静态库，`#include "msgbus_kit.h"`。
2. 业务模块继承 `Tool::Object`，实现 `name()`，在 `MSG_INIT` 内订阅。
3. 所有模块构造后调一次 `Bus::instance()->startup()`。
4. 模块间用 `publish` / `invoke` 通信，topic 用 `constexpr const char*` 集中定义。

## 规范

- **topic 命名**：`kPub*`=广播、`kReq*`=调用、`kNotify*`=通知（沿用 axi_editor 约定），用 `constexpr const char*` 集中定义。
- **invoke timeout 必传**：`invoke` 签名无默认值，调用方必须显式指定，避免永久阻塞。
- **invoke 一对一**：同一 topic 勿多处 `MSG_BIND_INVOKE`，重复注册会被拒绝。
- **worker 对象析构**：跨线程对象（`ObjType::Worker`）必须在 worker 线程析构（`deleteLater`），勿在主线程直接 `delete`（Qt 亲和性约束）。
- **MSG_INIT 只做订阅注册**：`init()` 在 `startup()` 调用线程执行，不要在其中访问线程相关数据；实际处理在 handler 里、由 `invokeMethod` 投递到对象线程执行。
- **publish 同线程同步、跨线程异步**：跨线程订阅者收到是异步的，调用方不要假设 publish 返回时订阅者已处理完。

## 不做（边界）

- 通配符订阅、消息持久化/日志、QoS 优先级、跨进程/跨网络、动态服务发现、Action 长任务。

## 设计文档

详见 [DESIGN.md](DESIGN.md)：需求梳理、架构图、订阅/发布/invoke 时序图、线程模型、与原版 msgframe 对齐差异。
