#include "app/FolderCoverProvider.h"

#include "app/PreviewRenderers.h"
#include "core/FileIcons.h"

#include <QDir>
#include <QFileInfo>
#include <QImage>
#include <QImageReader>
#include <QQuickTextureFactory>
#include <QSet>
#include <QUrl>

#include <atomic>
#include <memory>
#include <mutex>

namespace {

constexpr int kDefaultSide = 256;
constexpr int kMaxSide = 512;
constexpr int kMaxScanned = 400;
constexpr int kTriesPerKind = 3;
constexpr qint64 kMaxImageBytes = 30 * 1024 * 1024;
constexpr qint64 kMaxImagePixels = 60 * 1000 * 1000;

enum Kind { ImageKind = 0, VideoKind, PdfKind, AppKind, KindCount };

int kindOf(const QFileInfo &info)
{
    static const QSet<QString> images = {QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
                                         QStringLiteral("webp"), QStringLiteral("gif"), QStringLiteral("bmp"),
                                         QStringLiteral("tif"), QStringLiteral("tiff")};
    static const QSet<QString> videos = {QStringLiteral("mp4"), QStringLiteral("mkv"), QStringLiteral("webm"),
                                         QStringLiteral("avi"), QStringLiteral("mov"), QStringLiteral("m4v")};
    const QString suffix = info.suffix().toLower();
    if (images.contains(suffix))
        return ImageKind;
    if (videos.contains(suffix))
        return VideoKind;
    if (suffix == QLatin1String("pdf"))
        return PdfKind;
    if (suffix == QLatin1String("appimage"))
        return AppKind;
    return -1;
}

QImage renderImage(const QString &path, int side)
{
    if (QFileInfo(path).size() > kMaxImageBytes)
        return {};

    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (size.isValid()) {
        if (qint64(size.width()) * size.height() > kMaxImagePixels)
            return {};
        reader.setScaledSize(size.scaled(side, side, Qt::KeepAspectRatio));
    }
    return reader.read();
}

QImage renderAppImage(const QString &path)
{
    const QString spec = FileIcons::iconForFile(path, QString());
    if (spec.isEmpty() || !FileIcons::isAbsoluteSpec(spec))
        return {};
    return QImage(FileIcons::decodeAbsoluteSpec(spec));
}

QImage renderCandidate(int kind, const QString &path, int side, const std::atomic_bool &cancelled)
{
    switch (kind) {
    case ImageKind:
        return renderImage(path, side);
    case VideoKind:
        return renderVideoThumbnail(path, side, cancelled);
    case PdfKind:
        return renderPdfPreview(path, side, cancelled);
    case AppKind:
        return renderAppImage(path);
    default:
        return {};
    }
}

QImage generateCover(const QString &folder, int side, const std::atomic_bool &cancelled)
{
    const QDir dir(folder);
    const QFileInfoList files = dir.entryInfoList(QDir::Files | QDir::Readable | QDir::NoDotAndDotDot,
                                                  QDir::Name | QDir::IgnoreCase);

    QStringList candidates[KindCount];
    int scanned = 0;
    for (const QFileInfo &info : files) {
        if (++scanned > kMaxScanned)
            break;
        const int kind = kindOf(info);
        if (kind >= 0 && candidates[kind].size() < kTriesPerKind)
            candidates[kind].append(info.absoluteFilePath());
    }

    for (int kind = 0; kind < KindCount; ++kind) {
        for (const QString &path : std::as_const(candidates[kind])) {
            if (cancelled.load(std::memory_order_relaxed))
                return {};
            const QImage image = renderCandidate(kind, path, side, cancelled);
            if (!image.isNull())
                return image;
        }
    }
    return {};
}

class CoverResponse;

struct CoverState
{
    QString path;
    int side = kDefaultSide;
    QImage image;
    bool notified = false;
    std::atomic_bool cancelled{false};
    std::mutex mutex;
    CoverResponse *response = nullptr;
};

class CoverTask : public QRunnable
{
public:
    explicit CoverTask(std::shared_ptr<CoverState> state)
        : m_state(std::move(state))
    {
    }

    void run() override;

private:
    std::shared_ptr<CoverState> m_state;
};

class CoverResponse : public QQuickImageResponse
{
public:
    explicit CoverResponse(std::shared_ptr<CoverState> state)
        : m_state(std::move(state))
    {
        m_state->response = this;
    }

    ~CoverResponse() override
    {
        m_state->cancelled.store(true, std::memory_order_release);
        std::lock_guard<std::mutex> lock(m_state->mutex);
        m_state->response = nullptr;
    }

    QQuickTextureFactory *textureFactory() const override
    {
        std::lock_guard<std::mutex> lock(m_state->mutex);
        if (m_state->image.isNull())
            return nullptr;
        return QQuickTextureFactory::textureFactoryForImage(m_state->image);
    }

    QString errorString() const override
    {
        std::lock_guard<std::mutex> lock(m_state->mutex);
        return m_state->image.isNull() ? QStringLiteral("no cover") : QString();
    }

    void cancel() override
    {
        m_state->cancelled.store(true, std::memory_order_release);
    }

private:
    std::shared_ptr<CoverState> m_state;
};

void CoverTask::run()
{
    if (!m_state->cancelled.load(std::memory_order_acquire) && !m_state->path.isEmpty())
        m_state->image = generateCover(m_state->path, m_state->side, m_state->cancelled);

    std::lock_guard<std::mutex> lock(m_state->mutex);
    if (m_state->response == nullptr || m_state->notified)
        return;
    m_state->notified = true;
    emit m_state->response->finished();
}

QString folderFromId(const QString &id)
{
    QString raw = id;
    const qsizetype query = raw.indexOf(QLatin1Char('?'));
    if (query >= 0)
        raw.truncate(query);

    QUrl url = QUrl::fromEncoded(raw.toUtf8());
    if (!url.isLocalFile())
        url = QUrl(QUrl::fromPercentEncoding(raw.toUtf8()));
    return url.isLocalFile() ? url.toLocalFile() : QString();
}

}

FolderCoverProvider::FolderCoverProvider(int maxThreads)
{
    m_pool.setMaxThreadCount(qMax(1, maxThreads));
    m_pool.setObjectName(QStringLiteral("ooze-files-covers"));
}

FolderCoverProvider::~FolderCoverProvider()
{
    m_pool.waitForDone();
}

QQuickImageResponse *FolderCoverProvider::requestImageResponse(const QString &id,
                                                               const QSize &requestedSize)
{
    auto state = std::make_shared<CoverState>();
    const QString folder = folderFromId(id);
    if (!folder.isEmpty() && QFileInfo(folder).isDir()) {
        state->path = folder;
        state->side = requestedSize.isValid() && requestedSize.width() > 0
            ? qBound(64, requestedSize.width(), kMaxSide)
            : kDefaultSide;
    }

    auto *response = new CoverResponse(state);
    m_pool.start(new CoverTask(std::move(state)));
    return response;
}
