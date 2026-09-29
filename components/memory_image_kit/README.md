# MemoryImageKit

可复用的 Qt/C++ 内存图组件。C++ 把 `QImage` 放进按 int id 寻址的池，QML 用 Scene Graph 画出来。修正了原实现的 `imageIdnex` 拼写，并把灰度图在上传 GPU 前转成 RGB32，避免部分驱动把 8bit 当 RGB 解导致缩略图变花。

## 组成

| 模块 | 文件 | 职责 |
|---|---|---|
| 对象池 | `src/memory_manager.h` | 模板 `MemoryManager<T>`：按 int id 存堆对象，删除后 id 可复用 |
| 图池门面 | `src/image_store.{h,cpp}` | `ImageStore` 单例，`put` 时深拷 `QImage` |
| 适配器 | `src/image_source_adapter.{h,cpp}` | id / 文件路径 → 一份独立 `QImage` |
| 绘制项 | `src/image_painter_item.{h,cpp}` | `QQuickItem`，Scene Graph 纹理绘制 |
| umbrella | `src/memory_image_kit.h` | 业务侧 `#include "memory_image_kit.h"` 即可 |

## 数据流

```
C++  QImage
  → ImageStore::put()           // 深拷进 MemoryManager<QImage>
  → id (从 1 起)
  → QML ImageSourceAdapter.imageIndex
  → Adapter 再 copy 一份
  → ImagePainterItem 上传 GPU（非 RGB 先转 RGB32）
```

`GetItem` 返回的指针在锁外使用，**生命周期由调用方保证**。跨线程、交给 GPU、`DeleteItem` 之后还要用，必须先深拷。`ImageStore::put` 和 `ImageSourceAdapter` 已经各自 copy 一次，QML 路径默认是安全的。

## 刷新链路

`ImagePainterItem` 只会画一张 `QImage`，不认内存 id。`ImageSourceAdapter` 是取图中间人：把 `imageIndex` / 文件路径变成自己手里的一份 `QImage`，再通知绘制项。

QML 一格的写法：

```qml
ImagePainterItem {
    source: ImageSourceAdapter { imageIndex: modelData }
}
```

引擎等价于：先 `adapter.imageIndex = id`，再 `painter.source = adapter`。

```
imageIndex = 3
    → Adapter.setImageIndex
        → ImageStore.get(3)
        → m_image = copy()              // 和池脱钩，remove(id) 后屏幕上的图还在
        → emit imageChanged()           // 通知「图好了」
              ↓
        ImagePainterItem::updateImage   // connect(imageChanged, updateImage)
            → getImage()                // Adapter 再 copy 一次
            → m_imageThumb = ...
            → QQuickItem::update()      // 标脏，并不立刻画
                  ↓ 下一帧 Scene Graph
            updatePaintNode
                → 灰度等格式转 RGB32
                → createTextureFromImage
                → 画出来
```

要点：

- `setSource` 时会 `connect(adapter.imageChanged, painter.updateImage)`，并主动调一次 `updateImage()`（因为第一次 `imageChanged` 可能发生在 connect 之前，避免漏第一帧）。
- `QQuickItem::update()` 继承自 Qt，不是本组件实现的。它只告诉 Scene Graph：这个 item 脏了，请在下一帧调用 `updatePaintNode()`。
- **Scene Graph** 是 Qt Quick 的 GPU 渲染树。QML 控件不会用 `QPainter` 立刻画像素，而是先变成节点（矩形、纹理、文字），由渲染线程提交给 GPU。`ImagePainterItem` 在 `updatePaintNode` 里挂的是 `QSGSimpleTextureNode`。

demo 里列表刷新是另一条绑定：`Repeater { model: DemoVm.imageIds }` 听 `imageIdsChanged`。`seed()` / `replaceLast()` / `removeLast()` emit 后 Repeater 重建格子，每个格子再走上面的 Adapter → Painter 链路。

## 使用

### 1. 注册（程序启动，QML load 之前）

```cpp
#include "memory_image_kit.h"

QQmlApplicationEngine engine;
ais::imgkit::registerTypes(&engine);   // ImagePainterItem / ImageSourceAdapter
                                       // + context 属性 MemoryImageStore
engine.load("qrc:/main.qml");
```

### 2. C++ 入库

```cpp
QImage img = ...;
int id = ais::imgkit::ImageStore::instance()->put(img);  // 失败返回 -1
// 不再需要时:
ais::imgkit::ImageStore::instance()->remove(id);
```

通用对象仍可直接用 `MemoryManager<T>`（API 与 axi_editor 对齐：`Instance` / `NewItem` / `GetItem` / `DeleteItem`）。

### 3. QML 绘制

```qml
import MemoryImageKit 1.0

ImagePainterItem {
    width: 120; height: 80
    fillMode: ImagePainterItem.PreserveAspectFit
    source: ImageSourceAdapter { imageIndex: thumbId }
}
```

`imageIndex <= 0` 视为空图。也可设 `source: "file:///path/to.png"` 直接读文件。

`fillMode`：`Stretch` / `PreserveAspectFit` / `PreserveAspectCrop`。

## 构建

本组件是 ComponentLib 的一部分，由顶层 CMake 统一构建。

### 从仓库根目录
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 \
      -DCOMP_BUILD_MEMORY_IMAGE_KIT=ON -DCOMP_BUILD_EXAMPLES=ON
cmake --build build -j$(nproc)
./build/components/memory_image_kit/example/memory_image_kit_demo
```

### 单测
```bash
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt5.15.2/5.15.2/gcc_64 -DCOMP_BUILD_TESTS=ON
cmake --build build -j$(nproc)
ctest --test-dir build -R memory_image_kit --output-on-failure
```

### Conan（从仓库根目录）
```bash
conan build . -pr:b default -s build_type=Debug
```

## 集成到宿主项目

1. 链接 `memory_image_kit` 静态库，`#include "memory_image_kit.h"`。
2. QML 引擎 load 之前调 `ais::imgkit::registerTypes(&engine)`。
3. C++ 用 `ImageStore::put/remove` 管理图；QML `import MemoryImageKit 1.0`，把 id 绑到 `ImageSourceAdapter.imageIndex`。
4. 不要把 `GetItem` 指针长期挂在别的线程或 Scene Graph 上，需要像素时再 `QImage::copy()`。

## 规范

- QML 列表缩略图走 **ImagePainterItem + Adapter**，不要用 `image://` ImageProvider 画需要反复刷新的同一张图（Provider 是一次性取走）。
- `put` 的图在入库后即可析构，池里已有独立拷贝。
- 从池取出再给 GPU / 跨线程，必须 copy；Adapter 已做这一步。
- id 从 1 起，`<= 0` 表示无效。删除后 id 会复用，业务侧不要缓存已 remove 的 id。
