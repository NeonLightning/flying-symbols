#include "FlyingSymbolItem.h"

#include <QColor>
#include <QFont>
#include <QImage>
#include <QPainter>
#include <QPainterPath>
#include <QQuickItem>
#include <QSvgRenderer>
#include <QUrl>

FlyingSymbolItem::FlyingSymbolItem(QQuickItem *parent)
    : QQuickPaintedItem(parent)
{
    setAntialiasing(true);
    setOpaquePainting(false);
}

void FlyingSymbolItem::setAssetRoot(const QUrl &root)
{
    if (m_assetRoot == root)
        return;
    m_assetRoot = root;
    loadAssets();
    emit assetRootChanged();
    update();
}

void FlyingSymbolItem::setMarks(const QVariantList &marks)
{
    m_marks = marks;
    update();
    emit marksChanged();
}

void FlyingSymbolItem::setIconStyle(int style)
{
    style = qBound(0, style, 6);
    if (m_iconStyle == style)
        return;
    m_iconStyle = style;
    loadAssets();
    emit iconStyleChanged();
    update();
}

QImage FlyingSymbolItem::loadSvg(const QString &name, const QSize &size) const
{
    const QUrl url = m_assetRoot.resolved(QUrl(name));
    QSvgRenderer svg(url.toLocalFile());
    if (!svg.isValid())
        return {};

    QImage image(size, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    svg.render(&painter, QRectF(QPointF(0, 0), QSizeF(size)));
    return image;
}

void FlyingSymbolItem::loadAssets()
{
    const QStringList vectorNames = {
        QString(), QStringLiteral("skull-only.svg"), QStringLiteral("anarchy.svg"),
        QStringLiteral("lightning-flat.svg")
    };
    m_vectorMask = m_iconStyle < vectorNames.size() && !vectorNames.at(m_iconStyle).isEmpty()
        ? loadSvg(vectorNames.at(m_iconStyle), QSize(256, 256)) : QImage();
    m_prideSkull = m_iconStyle == 0
        ? loadSvg(QStringLiteral("pride-skull.svg"), QSize(256, 256)) : QImage();

    if (m_iconStyle >= 1 && m_iconStyle <= 6) {
        const QUrl atlasUrl = m_assetRoot.resolved(QUrl(QStringLiteral("pride-glyphs.png")));
        m_prideAtlas.load(atlasUrl.toLocalFile());
    } else {
        m_prideAtlas = QImage();
    }
}

void FlyingSymbolItem::paint(QPainter *painter)
{
    if (m_marks.isEmpty())
        return;

    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::TextAntialiasing);
    painter->setRenderHint(QPainter::SmoothPixmapTransform);

    QImage tintedMask;
    QColor maskColor;
    for (const QVariant &entry : m_marks) {
        const QVariantMap mark = entry.toMap();
        const QRectF target(mark.value(QStringLiteral("x")).toReal(),
                            mark.value(QStringLiteral("y")).toReal(),
                            mark.value(QStringLiteral("width")).toReal(),
                            mark.value(QStringLiteral("height")).toReal());
        const qreal opacity = qBound(0.0, mark.value(QStringLiteral("opacity")).toReal(), 1.0);
        if (target.isEmpty() || opacity <= 0)
            continue;

        painter->save();
        painter->setOpacity(opacity);
        const bool pride = mark.value(QStringLiteral("pride")).toBool();
        if (pride && m_iconStyle == 0 && !m_prideSkull.isNull()) {
            painter->drawImage(target, m_prideSkull);
        } else if (pride && !m_prideAtlas.isNull()) {
            const QRectF source(mark.value(QStringLiteral("tileX")).toReal(),
                                mark.value(QStringLiteral("tileY")).toReal(), 200, 200);
            painter->drawImage(target, m_prideAtlas, source);
        } else if (!m_vectorMask.isNull()) {
            const QColor color = mark.value(QStringLiteral("color")).value<QColor>();
            if (tintedMask.isNull() || maskColor != color) {
                tintedMask = m_vectorMask;
                QPainter tintPainter(&tintedMask);
                tintPainter.setCompositionMode(QPainter::CompositionMode_SourceIn);
                tintPainter.fillRect(tintedMask.rect(), color);
                maskColor = color;
            }
            painter->drawImage(target, tintedMask);
        } else {
            QFont font(mark.value(QStringLiteral("fontFamily")).toString());
            font.setPixelSize(qMax(1, qRound(target.height())));
            painter->setFont(font);
            painter->setPen(mark.value(QStringLiteral("color")).value<QColor>());
            painter->drawText(target, Qt::AlignCenter, mark.value(QStringLiteral("symbol")).toString());
        }
        painter->restore();
    }
}
