#pragma once

#include <QColor>
#include <QHash>
#include <QPixmap>
#include <QQuickImageProvider>
#include <QSize>

class IconProvider : public QQuickImageProvider
{
public:
    explicit IconProvider(int maxCacheEntries = 512);

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;

    QPixmap pixmap(const QString &name, int pixels, bool linkEmblem,
                   const QColor &tint = QColor(), int tintStrength = 0);

    void clearCache();

private:
    QPixmap fallbackPixmap(int pixels) const;
    QPixmap linkEmblemPixmap(int pixels) const;
    QPixmap fallbackLinkEmblem(int pixels) const;
    QPixmap withLinkEmblem(const QPixmap &base) const;
    QPixmap withTint(const QPixmap &base, const QColor &tint, int strength) const;

    QHash<QString, QPixmap> m_cache;
    int m_maxCacheEntries = 512;
};
