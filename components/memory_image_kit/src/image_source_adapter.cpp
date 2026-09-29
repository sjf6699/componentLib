#include "image_source_adapter.h"

#include <QFile>

#include "image_store.h"

namespace ais
{
namespace imgkit
{

ImageSourceAdapter::ImageSourceAdapter(QObject* parent) : QObject(parent) {}

QUrl ImageSourceAdapter::source() const
{
    return m_source;
}

void ImageSourceAdapter::setSource(const QUrl& url)
{
    if (m_source == url) {
        return;
    }
    m_source = url;
    loadUrlImage(m_source);
    emit sourceChanged();
}

int ImageSourceAdapter::imageIndex() const
{
    return m_imageIndex;
}

void ImageSourceAdapter::setImageIndex(int id)
{
    if (m_imageIndex == id) {
        return;
    }
    m_imageIndex = id;
    setImage(m_imageIndex);
    emit imageIndexChanged();
}

QString ImageSourceAdapter::error() const
{
    return m_error;
}

QImage ImageSourceAdapter::getImage() const
{
    return m_image.copy();
}

void ImageSourceAdapter::setImage(const QImage& image)
{
    if (image.isNull()) {
        setError(QStringLiteral("image is null"));
        m_image = QImage();
        emit imageChanged();
        return;
    }
    m_error.clear();
    m_image = image.copy();
    emit imageChanged();
}

void ImageSourceAdapter::setImage(const QString& imagePath)
{
    setSource(QUrl::fromLocalFile(imagePath));
}

void ImageSourceAdapter::setImage(int imageIndex)
{
    if (imageIndex <= 0) {
        m_image = QImage();
        emit imageChanged();
        return;
    }
    QImage* image = ImageStore::instance()->get(imageIndex);
    if (!image || image->isNull()) {
        setError(QStringLiteral("image is null"));
        m_image = QImage();
        emit imageChanged();
        return;
    }
    m_error.clear();
    m_image = image->copy();
    emit imageChanged();
}

void ImageSourceAdapter::loadUrlImage(const QUrl& url)
{
    const QString scheme = url.scheme();
    QString path;
    if (scheme.isEmpty()) {
        path = url.path();
    } else if (scheme == QLatin1String("file")) {
        path = url.toLocalFile();
    } else if (scheme == QLatin1String("qrc")) {
        path = url.toString().mid(3);
    } else {
        setError(QStringLiteral("Not Supported ") + url.toDisplayString());
        emit imageChanged();
        return;
    }
    if (!QFile::exists(path) || !m_image.load(path)) {
        setError(QStringLiteral("Not exists ") + path);
        m_image = QImage();
    } else {
        m_error.clear();
    }
    emit imageChanged();
}

void ImageSourceAdapter::setError(const QString& err)
{
    if (m_error == err) {
        return;
    }
    m_error = err;
    emit errorChanged();
}

} // namespace imgkit
} // namespace ais
