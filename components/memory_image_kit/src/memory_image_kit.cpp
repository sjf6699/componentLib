#include "memory_image_kit.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QtQml>

namespace ais
{
namespace imgkit
{

void registerTypes(QQmlEngine* engine)
{
    qmlRegisterType<ImagePainterItem>("MemoryImageKit", 1, 0, "ImagePainterItem");
    qmlRegisterType<ImageSourceAdapter>("MemoryImageKit", 1, 0, "ImageSourceAdapter");
    if (engine) {
        engine->rootContext()->setContextProperty(QStringLiteral("MemoryImageStore"),
                                                  ImageStore::instance());
    }
}

} // namespace imgkit
} // namespace ais
