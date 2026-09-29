#ifndef IMAGE_STORE_H
#define IMAGE_STORE_H

#include <QImage>
#include <QList>
#include <QObject>

#include "memory_image_global.h"
#include "memory_manager.h"

namespace ais
{
namespace imgkit
{

/**
 * @brief QImage 池的 QML/C++ 门面。put 时深拷，避免调用方临时图析构后变花。
 *
 * GetItem 指针仍受 MemoryManager 生命周期约束；QML 侧请用 ImageSourceAdapter
 *（它会再 copy 一份再交给 ImagePainterItem）。
 */
class MEMORY_IMAGE_KIT_EXPORT ImageStore : public QObject
{
    Q_OBJECT
public:
    static ImageStore* instance();

    /// 深拷入库，返回 id（从 1 起；失败返回 -1）
    Q_INVOKABLE int put(const QImage& image);
    Q_INVOKABLE void remove(int id);
    Q_INVOKABLE void removeList(const QList<int>& ids);

    QImage* get(int id);

private:
    explicit ImageStore(QObject* parent = nullptr);
    ImageStore(const ImageStore&) = delete;
    ImageStore& operator=(const ImageStore&) = delete;
};

} // namespace imgkit
} // namespace ais

#endif // IMAGE_STORE_H
