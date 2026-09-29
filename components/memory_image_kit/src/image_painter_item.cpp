#include "image_painter_item.h"

#include <QtMath>
#include <QQuickWindow>
#include <QSGSimpleTextureNode>
#include <QSGTexture>

namespace ais
{
namespace imgkit
{

ImagePainterItem::ImagePainterItem(QQuickItem* parent) : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
}

void ImagePainterItem::updateImage()
{
    if (!m_source) {
        return;
    }
    const QImage img = m_source->getImage();
    m_imageThumb = img.isNull() ? QImage() : img;
    update();
}

QRectF ImagePainterItem::toFillModeRect(int imageWidth, int imageHeight) const
{
    if (imageWidth == 0 || imageHeight == 0) {
        return boundingRect();
    }
    const QRectF rect = boundingRect();
    if (m_fillMode == Stretch) {
        return rect;
    }

    const double rectWidth = rect.width();
    const double rectHeight = rect.height();
    const double imageRatio = imageWidth * 1.0 / imageHeight;
    const double rectRatio = rectWidth * 1.0 / rectHeight;
    double newImageWidth = 0;
    double newImageHeight = 0;

    if (m_fillMode == PreserveAspectFit) {
        if (imageRatio > rectRatio) {
            newImageWidth = rectWidth;
            newImageHeight = rectWidth / imageRatio;
        } else {
            newImageHeight = rectHeight;
            newImageWidth = rectHeight * imageRatio;
        }
    } else {
        if (imageRatio > rectRatio) {
            if (rectWidth > imageWidth) {
                newImageWidth = imageWidth;
                newImageHeight = imageWidth / imageRatio;
            } else {
                newImageWidth = rectWidth;
                newImageHeight = rectWidth / imageRatio;
            }
        } else {
            if (rectHeight > imageHeight) {
                newImageHeight = imageHeight;
                newImageWidth = imageHeight * imageRatio;
            } else {
                newImageHeight = rectHeight;
                newImageWidth = rectHeight * imageRatio;
            }
        }
    }
    const double x = (rectWidth - newImageWidth) / 2;
    const double y = (rectHeight - newImageHeight) / 2;
    return QRectF(x, y, newImageWidth, newImageHeight);
}

QSGNode* ImagePainterItem::updatePaintNode(QSGNode* oldNode, QQuickItem::UpdatePaintNodeData*)
{
    if (m_imageThumb.isNull() || !window()) {
        delete oldNode;
        return nullptr;
    }

    auto* node = static_cast<QSGSimpleTextureNode*>(oldNode);
    if (!node) {
        node = new QSGSimpleTextureNode();
    }

    const QRectF rect = toFillModeRect(m_imageThumb.width(), m_imageThumb.height());
    const qreal dpr = window()->devicePixelRatio();
    int tw = qMax(1, qRound(rect.width() * dpr));
    int th = qMax(1, qRound(rect.height() * dpr));
    const double imageRatio =
        static_cast<double>(m_imageThumb.width()) / static_cast<double>(m_imageThumb.height());
    if (tw > 0 && th > 0 && imageRatio > 0.0) {
        const double targetRatio = static_cast<double>(tw) / static_cast<double>(th);
        if (targetRatio > imageRatio) {
            tw = qMax(1, qRound(th * imageRatio));
        } else {
            th = qMax(1, qRound(tw / imageRatio));
        }
    }

    QImage upload = m_imageThumb;
    if (upload.format() != QImage::Format_RGB32 && upload.format() != QImage::Format_ARGB32 &&
        upload.format() != QImage::Format_ARGB32_Premultiplied &&
        upload.format() != QImage::Format_RGB888) {
        upload = upload.convertToFormat(QImage::Format_RGB32);
    }
    if (upload.width() != tw || upload.height() != th) {
        upload = upload.scaled(tw, th, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }

    QSGTexture* tex = window()->createTextureFromImage(upload, QQuickWindow::TextureIsOpaque);
    if (!tex) {
        delete node;
        return nullptr;
    }
    tex->setFiltering(QSGTexture::Linear);
    node->setRect(rect);
    node->markDirty(QSGNode::DirtyForceUpdate);
    node->setTexture(tex);
    node->setOwnsTexture(true);
    return node;
}

void ImagePainterItem::geometryChanged(const QRectF& newGeometry, const QRectF& oldGeometry)
{
    QQuickItem::geometryChanged(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        update();
    }
}

void ImagePainterItem::itemChange(ItemChange change, const ItemChangeData& data)
{
    if (change == ItemDevicePixelRatioHasChanged || change == ItemSceneChange) {
        update();
    }
    QQuickItem::itemChange(change, data);
}

ImageSourceAdapter* ImagePainterItem::source() const
{
    return m_source;
}

void ImagePainterItem::setSource(ImageSourceAdapter* adapter)
{
    if (m_source == adapter) {
        return;
    }
    if (m_source) {
        QObject::disconnect(m_source, &ImageSourceAdapter::imageChanged, this,
                            &ImagePainterItem::updateImage);
    }
    m_source = adapter;
    if (!m_source) {
        m_imageThumb = QImage();
        update();
        emit sourceChanged();
        return;
    }
    updateImage();
    connect(m_source, &ImageSourceAdapter::imageChanged, this, &ImagePainterItem::updateImage);
    emit sourceChanged();
}

ImagePainterItem::FillMode ImagePainterItem::fillMode() const
{
    return m_fillMode;
}

void ImagePainterItem::setFillMode(FillMode mode)
{
    if (m_fillMode == mode) {
        return;
    }
    m_fillMode = mode;
    update();
    emit fillModeChanged();
}

} // namespace imgkit
} // namespace ais
