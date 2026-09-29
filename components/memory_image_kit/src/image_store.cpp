#include "image_store.h"

namespace ais
{
namespace imgkit
{

ImageStore* ImageStore::instance()
{
    static ImageStore store;
    return &store;
}

ImageStore::ImageStore(QObject* parent) : QObject(parent) {}

int ImageStore::put(const QImage& image)
{
    if (image.isNull()) {
        return -1;
    }
    int id = -1;
    MemoryManager<QImage>::Instance().NewItem(id, image.copy());
    return id;
}

void ImageStore::remove(int id)
{
    if (id <= 0) {
        return;
    }
    MemoryManager<QImage>::Instance().DeleteItem(id);
}

void ImageStore::removeList(const QList<int>& ids)
{
    for (int id : ids) {
        remove(id);
    }
}

QImage* ImageStore::get(int id)
{
    if (id <= 0) {
        return nullptr;
    }
    return MemoryManager<QImage>::Instance().GetItem(id);
}

} // namespace imgkit
} // namespace ais
