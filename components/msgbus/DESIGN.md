# MsgBus 组件设计文档

> 状态：设计阶段（未实现）
> 定位：单进程内、基于字符串 topic 的发布/订阅 + 同步调用消息总线
> 复刻自 axi_editor 的 `ais::qmsg`(msgframe) 语义，蒸馏为 loading_kit 可复用组件

---

## 0. 背景与定位

axi_editor 历史上用自研 `msgframe`（Conan 私有包 `msgframe/1.2.0.2@ais/develop`）做跨模块通信，核心是 `Object` 基类 + `MSG_BIND` 声明式订阅 + `publish`/`invoke` 双语义。本组件在**不依赖原包、不跨进程**的前提下，复刻其进程内核心能力，作为 loading_kit 的第三个组件。

**做**：声明式订阅、一对多异步发布、一对一同步调用、订阅随生命周期自动失效、（梯度2）按线程亲和性投递。

**不做**：通配符订阅、消息持久化/日志、QoS 优先级、跨进程/跨网络、动态服务发现、Action 长任务。

---

## 1. 需求梳理

### 1.1 功能点清单

| 编号 | 功能 | 优先级 | 梯度 |
|------|------|--------|------|
| F1 | `Object` 基类：模块继承后获得订阅/发布/调用能力 | P0 | 1 |
| F2 | `MSG_BIND(topic, method)` 声明式订阅，绑成员函数 | P0 | 1 |
| F3 | `publish(topic, payload)` 一对多异步广播 | P0 | 1 |
| F4 | `invoke(topic, payload, timeout)` 一对一同步请求-响应 | P1 | 1 |
| F5 | `Message`/`Response` 信封与响应封装 | P0 | 1 |
| F6 | 订阅随 `Object` 析构自动失效（RAII，防野指针） | P0 | 1 |
| F7 | `Bus` 单例：注册/路由/分发编排 | P0 | 1 |
| F8 | 跨线程投递到目标 Object 所在线程（`ObjType` + `Threads`） | P2 | 2 |
| F9 | invoke 跨线程阻塞等待（`QEventLoop` + timeout） | P2 | 2 |
| F10 | 错误处理：无订阅者/无处理者/超时 | P1 | 1 |
| F11 | 通配符订阅 `camera/*` | P3 | 不做 |
| F12 | 消息持久化、QoS、跨进程 | P3 | 不做 |

### 1.2 两种消息语义（核心）

| 语义 | handler 签名 | 模式 | 路由 | 对应原版 |
|------|-------------|------|------|---------|
| **Notify（通知）** | `void(const QVariant&)` | 一对多广播，fire-and-forget | 查所有订阅者，逐个调 | publish |
| **Invoke（调用）** | `QVariant(const QVariant&)` | 一对一请求-响应，阻塞等返回 | 查唯一处理者，回填返回值 | invoke |

同一 topic 是 notify 还是 invoke，由 `MSG_BIND` 绑定的 handler 签名决定，两套注册表分开维护。

### 1.3 invoke 需求专项梳理

invoke 是最容易出错的部分，单独列决策：

| 决策点 | 选择 | 说明 |
|--------|------|------|
| 阻塞方式 | `QEventLoop` + `timeout` | 调用者阻塞，不占 CPU；超时自动退出 |
| 同线程 invoke | 直接调用 + 立即返回 | 不走事件队列，避免死锁（见 1.4） |
| 跨线程 invoke | `invokeMethod(Queued)` 投递 + `feedback` 信号唤醒 | 目标线程事件循环处理 |
| 多处理者 | 报错/取第一个 | invoke 语义是一对一，多注册视为配置错误 |
| 无处理者 | 立即返回失败状态 | 不阻塞等待 |
| 返回值类型 | `QVariant` | 与 payload 一致，弱类型 |
| 超时默认 | 3000ms | 可配，工业场景避免永久阻塞 |

### 1.4 关键约束：避免 invoke 死锁

```
危险场景：调用者与处理者在同一线程，invoke 若走 Queued 投递，
         处理者 handler 需本线程事件循环调度才能执行，
         但调用者正阻塞在 QEventLoop 等响应 → 死锁。
解决：同线程时 invoke 直接同步调用 handler，拿返回值立即返回，不进 QEventLoop。
      仅跨线程时才投递 + QEventLoop 等待。
```

这是梯度2 的核心难点，梯度1 全主线程天然不存在此问题（全部直接调用）。

### 1.5 生命周期约束

- `MSG_BIND` 绑定 `this`，订阅记录挂在 `Object` 自身的 `Dispatcher` 上
- `Object` 析构时，`Bus` 的订阅表中移除该 Object 的所有条目
- **不允许**出现 Object 已销毁但 `Bus` 仍持有其 handler 的情况（防野指针）
- 注册时机：`Object` 构造时自动注册到 `Bus`，`MSG_INIT` 由 `Bus::startup()` 统一触发

---

## 2. 架构设计

### 2.1 组件划分

```mermaid
graph TB
    subgraph "宿主进程（单进程）"
        subgraph "MsgBus 组件"
            Bus["Bus 单例<br/>注册/路由/分发编排"]
            Router["Router<br/>topic→订阅者/处理者表"]
            Threads["Threads<br/>线程池（梯度2）"]
            Message["Message<br/>消息信封"]
            Response["Response<br/>invoke响应"]
        end
        subgraph "业务模块"
            O1["Object A<br/>+Dispatcher"]
            O2["Object B<br/>+Dispatcher"]
            O3["Object C<br/>+Dispatcher"]
        end
    end
    Bus --> Router
    Bus --> Threads
    Router -.注册订阅.-> O1
    Router -.注册订阅.-> O2
    Router -.注册订阅.-> O3
    O1 -->|publish/invoke| Bus
    O2 -->|publish/invoke| Bus
    O3 -->|publish/invoke| Bus
```

### 2.2 职责表

| 组件 | 职责 | 梯度1 | 梯度2 |
|------|------|-------|-------|
| `Object` | 模块基类；持有 `Dispatcher`；提供 `publish`/`invoke`/`MSG_BIND` | ✅ | ✅ |
| `Dispatcher` | Object 内部收件箱；`topic→handler` 映射；按 topic 找 handler 执行 | ✅（可内联） | ✅ |
| `Bus` | 单例；`registe`；持有 `Router`/`Threads`；`startup` 触发各 Object `MSG_INIT` | ✅ | ✅ |
| `Router` | 两张表：notify 订阅者列表 + invoke 处理者；线程安全查找 | ✅ | ✅ |
| `Threads` | 按 `ObjType` 分配 QThread；提供目标线程投递 | ❌ | ✅ |
| `Message` | 信封：topic/from/payload/feedback | ✅ | ✅ |
| `Response` | invoke 返回值 + 状态（OK/NoHandler/Timeout） | ✅ | ✅ |

### 2.3 与原版 msgframe 的对齐与差异

| 维度 | 原版 msgframe | 本复刻版 | 说明 |
|------|-------------|---------|------|
| 命名空间 | `ais::qmsg` | `Tool` | 沿用 loading_kit 工具型命名空间 |
| 基类名 | `Object` | `Object` | 对齐 |
| 订阅宏 | `MSG_INIT`/`MSG_BIND` | `MSG_INIT`/`MSG_BIND` | 完全对齐，业务代码可平滑迁移 |
| 发布/调用 | `publish`/`invoke` | `publish`/`invoke` | 完全对齐 |
| 容器 | `Container` | `Bus`（合并编排职责） | 简化，单例即编排者 |
| 线程模型 | `ObjType`+`Threads` 现役 | 梯度2 再加 | 梯度1 单线程先跑通 |
| 通配符 | 无 | 无 | 一致 |
| QoS/持久化/跨进程 | 无 | 无 | 一致 |
| 强类型 | 无（QVariant） | 无（QVariant） | 一致，弱类型 |

---

## 3. 核心接口定义

### 3.1 `Object`（模块基类）

```cpp
namespace Tool {

/// 消息处理 handler 签名
using NotifyHandler = std::function<void(const QVariant&)>;
using InvokeHandler = std::function<QVariant(const QVariant&)>;

/// invoke 返回状态
enum class InvokeStatus {
    Ok,         ///< 成功，response.value 有效
    NoHandler,  ///< 无处理者注册该 topic
    Timeout,    ///< 超时未响应
};

/// invoke 响应封装
struct Response {
    InvokeStatus status = InvokeStatus::NoHandler;
    QVariant value;     ///< 成功时的返回值
    bool ok() const { return status == InvokeStatus::Ok; }
};

/// 模块基类：继承后获得订阅/发布/调用能力
class MSGBUS_EXPORT Object
{
public:
    Object();
    virtual ~Object();

    /// 订阅 notify（一对多）。由 MSG_BIND 宏调用，一般不直接用。
    void bind(const QString& topic, NotifyHandler h);
    /// 注册 invoke 处理者（一对一）。由 MSG_BIND 宏调用。
    void bindInvoke(const QString& topic, InvokeHandler h);

    /// 异步发布：一对多广播，fire-and-forget。
    void publish(const QString& topic, const QVariant& payload = {});

    /// 同步调用：一对一请求-响应，阻塞到 timeout。
    Response invoke(const QString& topic, const QVariant& payload = {},
                    int timeoutMs = 3000);

protected:
    /// 子类重写：在此用 MSG_BIND 声明订阅。由 Bus::startup() 触发。
    virtual void init() {}

private:
    friend class Bus;
    std::unique_ptr<Dispatcher> m_dispatcher;
};

} // namespace Tool
```

### 3.2 订阅宏

```cpp
#define MSG_INIT void init() override
#define MSG_BIND(topic, method) \
    bind(topic, [this](const QVariant& v) { \
        std::remove_pointer_t<decltype(this)>::method(v); \
    })
```

> 设计说明：宏内部包成 `std::function`，绑 `this`。原版用成员函数指针 `&Class::method`，本版用 lambda 捕获 `this` 等价且更灵活（可绑带状态的回调）。生命周期由 Object 析构统一清理。

### 3.3 `Bus`（单例）

```cpp
namespace Tool {

class MSGBUS_EXPORT Bus
{
public:
    static Bus* instance();

    /// 注册模块。Object 构造时自动调用，一般不直接用。
    void registe(Object* obj);

    /// 启动：触发所有已注册 Object 的 init()（即 MSG_INIT 块）。
    /// 必须在所有模块构造完成后、业务运行前调用一次。
    void startup();

    /// （梯度2）设置 Object 的线程亲和性，默认主线程。
    void setObjType(Object* obj, ObjType type);

private:
    Bus();
    friend class Object;
    std::unique_ptr<Router> m_router;
    std::unique_ptr<Threads> m_threads;   // 梯度2 启用
    bool m_started = false;
};

} // namespace Tool
```

### 3.4 `Message`（信封）

```cpp
namespace Tool {

struct Message {
    QString topic;       ///< 主题
    QString from;        ///< 发送者标识（Object 名/地址）
    QVariant payload;    ///< 载荷
    QVariant feedback;   ///< invoke 返回值回填通道（梯度2 跨线程用）
};

} // namespace Tool
```

---

## 4. 工作流程图例

### 4.1 订阅流程（`MSG_BIND` → 注册到 Router）

```mermaid
sequenceDiagram
    participant App as 宿主启动
    participant Bus as Bus 单例
    participant Obj as Object B
    participant Disp as B::Dispatcher
    participant Router as Router

    App->>Obj: new ObjectB()
    Obj->>Bus: registe(this)
    Bus->>Router: 记录 ObjectB 已注册
    App->>Bus: startup()
    Bus->>Obj: init()  [触发 MSG_INIT 块]
    Obj->>Disp: MSG_BIND(kPubXxx, onXxx)
    Disp->>Router: 订阅表[kPubXxx].append(B)
    Note over Router: notify 表: topic→[B,...]
```

### 4.2 发布流程（`publish` 一对多）

```mermaid
sequenceDiagram
    participant A as Object A
    participant Bus as Bus
    participant Router as Router
    participant B as Object B (订阅)
    participant C as Object C (订阅)

    A->>Bus: publish(kPubXxx, payload)
    Bus->>Router: 查 notify 表[kPubXxx]
    Router-->>Bus: [B, C]
    Bus->>B: dispatch(Message)  [梯度1直连/梯度2投递线程]
    B->>B: Dispatcher 按 topic 找 handler 执行
    Bus->>C: dispatch(Message)
    C->>C: Dispatcher 按 topic 找 handler 执行
    Note over A: publish 立即返回，不等 B/C 执行完
```

### 4.3 invoke 请求-响应时序（梯度2 跨线程）

```mermaid
sequenceDiagram
    participant A as Object A (线程1)
    participant Bus as Bus
    participant Router as Router
    participant B as Object B (线程2)
    participant Loop as A 的 QEventLoop

    A->>Bus: invoke(kReqXxx, payload, 3000)
    Bus->>Router: 查 invoke 表[kReqXxx]
    Router-->>Bus: B
    alt 同线程
        Bus->>B: 直接调用 handler
        B-->>Bus: 返回值
        Bus-->>A: Response(Ok, value)  [不经 QEventLoop]
    else 跨线程
        Bus->>B: invokeMethod(Queued) 投递 Message
        A->>Loop: exec() 阻塞等待
        B->>B: 事件循环取出，执行 handler
        B-->>A: feedback 信号带返回值
        Loop-->>A: quit() 解阻塞
        Bus-->>A: Response(Ok, value)
    else 超时
        Loop->>Loop: QTimer 3000ms 触发
        Loop-->>A: quit()
        Bus-->>A: Response(Timeout)
    end
```

### 4.4 线程投递模型（梯度2）

```mermaid
graph LR
    subgraph 主线程
        Gui["Gui 类 Object<br/>（UI/VM）"]
    end
    subgraph 工作线程1
        PC["ProgramCenter 类 Object"]
    end
    subgraph 工作线程2
        Algo["AlgorithmCenter 类 Object"]
    end
    Bus["Bus"]
    Bus -.按 ObjType 分配.-> Gui
    Bus -.按 ObjType 分配.-> PC
    Bus -.按 ObjType 分配.-> Algo
    Gui -->|publish/invoke 经 Bus 投递到目标线程| PC
    PC -->|publish/invoke| Algo
```

> 梯度1：所有 Object 在主线程，`publish`/`invoke` 直接调用，无投递。
> 梯度2：`Object` 带 `ObjType`，`Threads` 为每类建 `QThread`，消息经 `QMetaObject::invokeMethod(obj, ..., Qt::QueuedConnection)` 投递到目标线程事件循环。

### 4.5 生命周期与防野指针

```mermaid
sequenceDiagram
    participant App
    participant B as Object B
    participant Bus as Bus
    participant Router as Router

    App->>B: new ObjectB()
    B->>Bus: registe(this)
    Note over Router: 订阅表含 B 的条目
    App->>B: delete B
    B->>Bus: ~Object() 通知注销
    Bus->>Router: 移除 B 的所有订阅/处理者条目
    Note over Router: 订阅表不再含 B
    Note over Bus: 后续 publish 不会触及已销毁的 B
```

---

## 5. 实现路线（三梯度）

### 梯度1：单线程最小可用版（核心闭环）

- `Object` + `MSG_BIND`/`publish`/`invoke` + `Dispatcher` + `Router` + `Message`/`Response`
- 全主线程，`publish`/`invoke` 直接同步调用
- `invoke` 同线程直接调用 handler 返回，不用 `QEventLoop`
- 验证：A publish → B 收到；A invoke → B 返回值；B 析构后 publish 不崩
- 产出：`msgbus_kit.h` + `src/*.{h,cpp}` + example 闭环 + 单测

### 梯度2：加线程模型

- 引入 `ObjType` + `Threads`，Object 分到不同 `QThread`
- `publish` 用 `Qt::QueuedConnection` 投递到目标线程
- `invoke` 跨线程走 `QEventLoop` + timeout + feedback 信号；同线程直调
- 解决 1.4 死锁约束
- 验证：跨线程 pub/sub；跨线程 invoke 带返回值；超时返回

### 梯度3：生产细节（按需）

- `Bus::startup` 编排顺序与错误上报
- `Router` 读写锁优化（多读少写场景）
- invoke 多处理者告警、无处理者日志
- 可选：消息日志（开发期调试用，非持久化）

---

## 6. 集成到 loading_kit

### 6.1 目录结构（遵循现有组件规范）

```
components/msgbus/
  CMakeLists.txt            # 入口：自举逻辑 + add_subdirectory(src/example/tests)
  README.md                 # 实现完成后补
  DESIGN.md                 # 本文件
  src/
    CMakeLists.txt          # 静态库 msgbus
    msgbus_global.h         # MSGBUS_EXPORT 导出宏
    msgbus_kit.h            # umbrella header
    object.{h,cpp}          # Object 基类 + 宏
    bus.{h,cpp}             # Bus 单例
    dispatcher.{h,cpp}      # Dispatcher（梯度1可内联进 Object）
    router.{h,cpp}          # Router 路由表
    threads.{h,cpp}         # Threads（梯度2）
    message.h               # Message / Response / InvokeStatus
  example/
    CMakeLists.txt
    main.cpp                # pub/sub/invoke 闭环 demo
  tests/
    CMakeLists.txt
    test_msgbus.cpp         # 单测
```

### 6.2 CMake 开关

顶层 `/home/axi/project/loading_kit/CMakeLists.txt` 新增：

```cmake
option(COMP_BUILD_MSGBUS "编译 MsgBus 组件" OFF)
if(COMP_BUILD_MSGBUS)
    add_subdirectory(components/msgbus)
    list(APPEND COMP_ENABLED_COMPONENTS msgbus)
endif()
```

### 6.3 命名约定

| 项 | 约定 |
|----|------|
| 命名空间 | `Tool`（与 translator 一致） |
| 导出宏 | `MSGBUS_EXPORT`（`msgbus_global.h`，shared/static 双模式） |
| umbrella | `msgbus_kit.h` |
| topic 前缀 | `kPub*`=发布，`kReq*`=调用，`kNotify*`=通知（沿用 axi_editor 约定） |
| topic 定义 | `constexpr const char*`，集中定义，配文档 |

### 6.4 典型用法

```cpp
#include "msgbus_kit.h"

using namespace Tool;

// 模块 B：订阅
class Camera : public Object {
    MSG_INIT {
        MSG_BIND("camera/result", onResult);
        bindInvoke("camera/grab", [this](const QVariant& in){
            return QVariant(grab());
        });
    }
    void onResult(const QVariant& v) { /* ... */ }
};

// 模块 A：发布/调用
class Vision : public Object {
    MSG_INIT { /* 订阅... */ }
    void run() {
        publish("camera/result", imageData);            // 广播
        auto resp = invoke("camera/grab", params, 3000); // 同步调用
        if (resp.ok()) use(resp.value);
    }
};

// 启动
int main() {
    Camera cam;
    Vision vis;
    Bus::instance()->startup();   // 触发各 init()
    vis.run();
}
```

---

## 7. 已确认决策与实现状态

5 条决策已定稿并落地（梯度1 + 梯度2 均已实现、编译并通过 example/单测验证）：

1. **invoke 超时**：超时时间由调用方传参，`invoke` 签名 `invoke(topic, payload, timeoutMs)` **无默认值**，强制调用方显式指定。✅ 已实现。
2. **invoke 多处理者**：**禁止**。`subscribeInvoke` 检测重复 → `qWarning` + `Q_ASSERT_X` 拒绝。✅ 已实现。
3. **publish 同步性**：同线程同步直调（`Qt::AutoConnection` 在同线程等价 `DirectConnection`），跨线程异步投递（`QueuedConnection`）。✅ 已实现（梯度2）。
4. **Dispatcher**：内联进 `Object`（成员 `QHash<QString, NotifyHandler>` + `QHash<QString, InvokeHandler>`），不单独成类。✅ 已实现。
5. **`from` 字段**：`Object::name()` 为纯虚，子类必须实现；`Message.from` 由框架在 `publish`/`invoke` 时自动填 `sender->name()`。✅ 已实现。

### 绑定 API 命名（后续追加决策）

为与 `MSG_BIND` 风格对称，invoke 绑定采用对称宏 `MSG_BIND_INVOKE`（而非裸函数 `bindInvoke`）：

```cpp
MSG_INIT {
    MSG_BIND("cam/result", onResult);                  // notify
    MSG_BIND_INVOKE("cam/grab", onGrab);               // invoke，成员方法
    MSG_BIND_INVOKE("cam/grab", [this](const QVariant& in){ return grab(in); });  // 或 lambda
}
```

- `MSG_BIND_INVOKE(topic, handler)` 展开为 `bindInvoke(topic, handler)`。
- `bindInvoke` 有两个重载：functor 版（接 lambda/`std::function`）+ 模板版（接返回 `QVariant` 的成员方法指针）。
- API 全貌：`MSG_INIT` / `MSG_BIND` / `MSG_BIND_INVOKE` 三个宏风格统一。

### 实现进度

| 梯度 | 内容 | 状态 |
|------|------|------|
| 梯度1 | 单线程闭环：`Object`/`Bus`/`Message`/`Response` + `MSG_INIT`/`MSG_BIND`/`MSG_BIND_INVOKE` + `publish`/`invoke` | ✅ 完成 |
| 梯度2 | 线程模型：`ObjType` + `Threads` + 路由表读写锁 + 跨线程投递 + `invoke` 的 `QEventLoop`/timeout/生命周期守卫 | ✅ 完成 |
| 梯度3a | 路由表按 topic 分 16 桶、每桶独立读写锁（不同 topic 并行） | ✅ 完成 |
| 梯度3b | startup 顺序上报、日志增强 | ⏳ 按需 |

### 验证

- example（跨线程）：Vision(主线程) publish/invoke ↔ Camera(worker 线程)，输出正确，exit 0。
- 单测：7 passed（pub/sub、invoke、invoke 无处理者、生命周期防野指针、**多线程并发 publish 不丢不串**）。
