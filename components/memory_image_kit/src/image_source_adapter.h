#ifndef IMAGE_SOURCE_ADAPTER_H
#define IMAGE_SOURCE_ADAPTER_H

#include <QImage>
#include <QObject>
#include <QString>
#include <QUrl>

#include "memory_image_global.h"

namespace ais
{
namespace imgkit
{

/**
 * @brief 把内存 id / 文件路径转成一份独立 QImage，供 ImagePainterItem 绘制。
 *
 * 从 MemoryManager 取图后立刻 copy，之后 DeleteItem 不影响已显示的图。
 */
class MEMORY_IMAGE_KIT_EXPORT ImageSourceAdapter : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged FINAL)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged FINAL)
    Q_PROPERTY(int imageIndex READ imageIndex WRITE setImageIndex NOTIFY imageIndexChanged FINAL)
public:
    explicit ImageSourceAdapter(QObject* parent = nullptr);

    QUrl source() const;
    void setSource(const QUrl& url);

    int imageIndex() const;
    void setImageIndex(int id);

    QString error() const;
    QImage getImage() const;

    void setImage(const QImage& image);
    void setImage(const QString& imagePath);
    void setImage(int imageIndex);

signals:
    void sourceChanged();
    void errorChanged();
    void imageChanged();
    void imageIndexChanged();

private:
    void loadUrlImage(const QUrl& url);
    void setError(const QString& err);

    QUrl m_source;
    QImage m_image;
    QString m_error;
    int m_imageIndex = 0;
};

} // namespace imgkit
} // namespace ais

#endif // IMAGE_SOURCE_ADAPTER_H
