#ifndef MEMORY_IMAGE_KIT_H
#define MEMORY_IMAGE_KIT_H

/**
 * @brief MemoryImageKit —— 内存图 id + QML 绘制组件
 *
 * 统一 umbrella header，业务侧 #include "memory_image_kit.h"。
 *
 * 组成：
 *   - MemoryManager<T>     按 int id 存堆对象（表操作有锁，指针生命周期调用方保证）
 *   - ImageStore           QImage 池门面，put 时深拷
 *   - ImageSourceAdapter   id / 文件 → 独立 QImage
 *   - ImagePainterItem     Scene Graph 绘制 Adapter 的图
 *
 * QML：import MemoryImageKit 1.0
 * C++：ais::imgkit::registerTypes(&engine);
 */

#include "image_painter_item.h"
#include "image_source_adapter.h"
#include "image_store.h"
#include "memory_manager.h"

class QQmlEngine;

namespace ais
{
namespace imgkit
{

MEMORY_IMAGE_KIT_EXPORT void registerTypes(QQmlEngine* engine);

} // namespace imgkit
} // namespace ais

#endif // MEMORY_IMAGE_KIT_H
