# LoadingKit

可复用的 Qt/C++ Loading 组件库。蒸馏自 axi_editor 的 loading 实现，修补了 key 机制架空、show/hide 跨层散落等问题。

## 组成

| 模块 | 文件 | 职责 |
|---|---|---|
| 控件层 | `src/qml/GlobalLoading.qml` | 唯一可视控件：key 计数 + 200ms 防闪 + 5min 超时 |
| 桥接层 | `src/loadingvm.{h,cpp}` | C++↔QML 信号中转单例，只 emit |
| 工具层 | `src/loadingguard.{h,cpp}` | RAII 自动 show/hide，唯一 key |
| 工具层 | `src/asynctaskhelper.{h,cpp}` | QtConcurrent + 线程池，三范式 |

## 三条使用范式

### 范式一：阻塞取值（重活中等时长）
```cpp
void foo() {
    ais::loading::LoadingGuard guard("处理中");
    auto ret = ais::loading::AsyncTaskRunner<QVariant>::runWithEventLoop(task, 10000);
}
```

### 范式二：真异步（长任务 10s+）
```cpp
auto guard = std::make_shared<ais::loading::LoadingGuard>("导入中");
ais::loading::AsyncTaskRunner<void>::run(task, [guard]() {
    guard->hide();   // 完成回调里关
});
```

### 范式三：QML 手动（必须带唯一 key）
```js
var key = "qml_" + Date.now()
LoadingVm.show(key, "导出中")
// 完成后:
LoadingVm.hide(key)
```

## 构建

本组件是 ComponentLib 的一部分，由顶层 CMake 统一构建。

### 从仓库根目录
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 \
      -DCOMP_BUILD_LOADING_KIT=ON -DCOMP_BUILD_EXAMPLES=ON
cmake --build build -j$(nproc)
./build/components/loading_kit/example/loading_kit_demo   # 示例
```

### Conan（从仓库根目录）
```bash
conan build . -pr:b default -s build_type=Debug
```

## 集成到宿主项目

1. 链接 `loading_kit` 静态库，`#include "loading_kit.h"`。
2. QML 引擎注册：`ctx->setContextProperty("LoadingVm", ais::loading::LoadingVm::instance());`
3. 宿主 QML 里挂载控件：
   ```qml
   Loader { source: "qrc:/loading_kit/GlobalLoading.qml"; anchors.fill: parent }
   ```
4. 控件层 `GlobalLoading.qml` 内的 `Rectangle` 可替换为项目自带全屏 loading。

## 规范

- C++ 长/中等任务一律用范式一/二，禁止裸调 `LoadingVm::show/hide`。
- QML 入口用范式三且**必须带唯一 key**，禁止匿名 `show()`/`hide()`。
- 后端业务层**禁止直接 `hide()`**，hide 责任归发起方（guard 或回调）。
- 长任务（>1s）必须跑工作线程/线程池，禁止在 GUI 线程干重活。
- `runWithEventLoop` 不在 QML 上下文调用；超时 try-catch。
