#ifndef IMAGE_PAINTER_ITEM_H
#define IMAGE_PAINTER_ITEM_H

#include <QImage>
#include <QQuickItem>

#include "image_source_adapter.h"
#include "memory_image_global.h"

namespace ais
{
namespace imgkit
{

/**
 * @brief 用 Scene Graph 纹理绘制 ImageSourceAdapter 里的 QImage。
 *
 * 灰度图上传前转为 RGB32，避免部分 GPU 驱动按 RGB 解像素导致缩略图变花。
 */
class MEMORY_IMAGE_KIT_EXPORT ImagePainterItem : public QQuickItem
{
    Q_OBJECT
    Q_PROPERTY(ImageSourceAdapter* source READ source WRITE setSource NOTIFY sourceChanged FINAL)
    Q_PROPERTY(FillMode fillMode READ fillMode WRITE setFillMode NOTIFY fillModeChanged FINAL)
public:
    enum FillMode { Stretch, PreserveAspectFit, PreserveAspectCrop };
    Q_ENUM(FillMode)

    explicit ImagePainterItem(QQuickItem* parent = nullptr);

    ImageSourceAdapter* source() const;
    void setSource(ImageSourceAdapter* adapter);

    FillMode fillMode() const;
    void setFillMode(FillMode mode);

public slots:
    void updateImage();

signals:
    void sourceChanged();
    void fillModeChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*) override;
    void geometryChanged(const QRectF& newGeometry, const QRectF& oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData& data) override;

private:
    QRectF toFillModeRect(int imageWidth, int imageHeight) const;

    QImage m_imageThumb;
    ImageSourceAdapter* m_source = nullptr;
    FillMode m_fillMode = Stretch;
};

} // namespace imgkit
} // namespace ais

#endif // IMAGE_PAINTER_ITEM_H
