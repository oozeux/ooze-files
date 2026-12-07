#include "core/SelectionSummary.h"

#include <QStringList>

namespace {

bool isArchiveMime(const QString &mime)
{
    static const QStringList known = {
        QStringLiteral("application/zip"),
        QStringLiteral("application/x-tar"),
        QStringLiteral("application/gzip"),
        QStringLiteral("application/x-gzip"),
        QStringLiteral("application/x-bzip2"),
        QStringLiteral("application/x-xz"),
        QStringLiteral("application/zstd"),
        QStringLiteral("application/x-7z-compressed"),
        QStringLiteral("application/vnd.rar"),
        QStringLiteral("application/x-rar"),
    };
    return known.contains(mime) || mime.endsWith(QLatin1String("-compressed-tar"));
}

bool isDocumentMime(const QString &mime)
{
    static const QStringList known = {
        QStringLiteral("application/pdf"),
        QStringLiteral("application/rtf"),
        QStringLiteral("text/rtf"),
        QStringLiteral("text/plain"),
        QStringLiteral("text/markdown"),
        QStringLiteral("text/csv"),
        QStringLiteral("application/epub+zip"),
        QStringLiteral("application/msword"),
    };
    return known.contains(mime)
        || mime.startsWith(QLatin1String("application/vnd.oasis.opendocument"))
        || mime.startsWith(QLatin1String("application/vnd.openxmlformats-officedocument"))
        || mime.startsWith(QLatin1String("application/vnd.ms-"));
}

}

namespace SelectionSummary {

Category categoryOf(const QString &mime)
{
    if (mime.startsWith(QLatin1String("image/")))
        return Category::Images;
    if (mime.startsWith(QLatin1String("audio/")))
        return Category::Audio;
    if (mime.startsWith(QLatin1String("video/")))
        return Category::Video;
    if (isArchiveMime(mime))
        return Category::Archives;
    if (isDocumentMime(mime))
        return Category::Documents;
    return Category::Other;
}

QString categoryId(Category category)
{
    switch (category) {
    case Category::Images:
        return QStringLiteral("images");
    case Category::Documents:
        return QStringLiteral("documents");
    case Category::Audio:
        return QStringLiteral("audio");
    case Category::Video:
        return QStringLiteral("video");
    case Category::Archives:
        return QStringLiteral("archives");
    case Category::Other:
        break;
    }
    return QStringLiteral("other");
}

Totals summarize(const QVector<Item> &items)
{
    Totals totals;
    for (const Item &item : items) {
        if (item.isDirectory) {
            ++totals.folders;
        } else {
            ++totals.files;
            if (item.size >= 0)
                totals.bytes += item.size;
            else
                totals.incomplete = true;
            ++totals.categories[size_t(categoryOf(item.mime))];
        }

        if (!item.modified.isValid())
            continue;
        if (!totals.newest.isValid() || item.modified > totals.newest)
            totals.newest = item.modified;
        if (!totals.oldest.isValid() || item.modified < totals.oldest)
            totals.oldest = item.modified;
    }
    return totals;
}

}
