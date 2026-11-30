#pragma once

#include <QQuickPaintedItem>
#include <QImage>
#include <QUrl>
#include <QVariantList>

class FlyingSymbolItem : public QQuickPaintedItem
{
    Q_OBJECT
    Q_PROPERTY(QUrl assetRoot READ assetRoot WRITE setAssetRoot NOTIFY assetRootChanged)
    Q_PROPERTY(QVariantList marks READ marks WRITE setMarks NOTIFY marksChanged)
    Q_PROPERTY(int iconStyle READ iconStyle WRITE setIconStyle NOTIFY iconStyleChanged)

public:
    explicit FlyingSymbolItem(QQuickItem *parent = nullptr);

    QUrl assetRoot() const { return m_assetRoot; }
    void setAssetRoot(const QUrl &root);
    QVariantList marks() const { return m_marks; }
    void setMarks(const QVariantList &marks);
    int iconStyle() const { return m_iconStyle; }
    void setIconStyle(int style);

    void paint(QPainter *painter) override;

signals:
    void assetRootChanged();
    void marksChanged();
    void iconStyleChanged();

private:
    void loadAssets();
    QImage loadSvg(const QString &name, const QSize &size) const;

    QUrl m_assetRoot;
    QVariantList m_marks;
    int m_iconStyle = 0;
    QImage m_vectorMask;
    QImage m_prideSkull;
    QImage m_prideAtlas;
};
