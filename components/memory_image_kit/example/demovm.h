#ifndef DEMOVM_H
#define DEMOVM_H

#include <QColor>
#include <QImage>
#include <QObject>
#include <QVariantList>

#include "memory_image_kit.h"

/**
 * @brief 演示 ImageStore 入库 + QML ImagePainterItem 绘制。
 */
class DemoVm : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList imageIds READ imageIds NOTIFY imageIdsChanged)
public:
    explicit DemoVm(QObject* parent = nullptr) : QObject(parent) { seed(); }

    QVariantList imageIds() const { return m_ids; }

    Q_INVOKABLE void seed()
    {
        clearStore();
        m_ids.clear();
        m_ids << putSolid(QColor(0x2d, 0x6a, 0x4f), 80, 50);
        m_ids << putSolid(QColor(0xc1, 0x12, 0x1f), 120, 80);
        m_ids << putSolid(QColor(0x1d, 0x4e, 0x89), 40, 90);
        m_ids << putGrayRamp(64, 64);
        emit imageIdsChanged();
    }

    Q_INVOKABLE void replaceLast()
    {
        if (m_ids.isEmpty()) {
            return;
        }
        const int oldId = m_ids.last().toInt();
        ais::imgkit::ImageStore::instance()->remove(oldId);
        m_ids.last() = putSolid(QColor(0xf4, 0xa2, 0x61), 96, 64);
        emit imageIdsChanged();
    }

    Q_INVOKABLE void removeLast()
    {
        if (m_ids.isEmpty()) {
            return;
        }
        ais::imgkit::ImageStore::instance()->remove(m_ids.last().toInt());
        m_ids.removeLast();
        emit imageIdsChanged();
    }

signals:
    void imageIdsChanged();

private:
    int putSolid(const QColor& color, int w, int h)
    {
        QImage img(w, h, QImage::Format_RGB32);
        img.fill(color);
        return ais::imgkit::ImageStore::instance()->put(img);
    }

    int putGrayRamp(int w, int h)
    {
        QImage img(w, h, QImage::Format_Grayscale8);
        for (int y = 0; y < h; ++y) {
            uchar* line = img.scanLine(y);
            for (int x = 0; x < w; ++x) {
                line[x] = static_cast<uchar>((x * 255) / qMax(1, w - 1));
            }
        }
        return ais::imgkit::ImageStore::instance()->put(img);
    }

    void clearStore()
    {
        QList<int> ids;
        ids.reserve(m_ids.size());
        for (const QVariant& v : m_ids) {
            ids.append(v.toInt());
        }
        ais::imgkit::ImageStore::instance()->removeList(ids);
    }

    QVariantList m_ids;
};

#endif // DEMOVM_H
