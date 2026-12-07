#include "core/FolderSize.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QMetaObject>

#include <set>
#include <utility>

#include <sys/stat.h>
#include <sys/types.h>

namespace FolderSize {

namespace {

qint64 blocksToBytes(const struct stat &st)
{
    return qint64(st.st_blocks) * 512;
}

}

qint64 diskUsage(const QString &path)
{
    struct stat st;
    if (::lstat(QFile::encodeName(path).constData(), &st) != 0)
        return 0;
    return blocksToBytes(st);
}

Totals compute(const QString &path, const CancelToken &token,
               const std::function<void(const Totals &)> &progress)
{
    Totals totals;
    totals.onDisk = diskUsage(path);

    std::set<std::pair<dev_t, ino_t>> linked;
    int visited = 0;

    QDirIterator it(path, QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        if (token.isCancelled())
            break;

        struct stat st;
        if (::lstat(QFile::encodeName(it.next()).constData(), &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                ++totals.folders;
                totals.onDisk += blocksToBytes(st);
            } else if (!S_ISREG(st.st_mode)) {
                totals.onDisk += blocksToBytes(st);
            } else if (st.st_nlink <= 1 || linked.insert({st.st_dev, st.st_ino}).second) {
                ++totals.files;
                totals.bytes += qint64(st.st_size);
                totals.onDisk += blocksToBytes(st);
            }
        }

        if (progress && ++visited % kProgressInterval == 0)
            progress(totals);
    }
    return totals;
}

}

FolderSizeService::FolderSizeService(QObject *parent)
    : QObject(parent)
    , m_token(std::make_shared<CancelToken>())
{
    m_pool.setMaxThreadCount(1);
}

FolderSizeService::~FolderSizeService()
{
    m_token->cancel();
    m_pool.waitForDone();
}

void FolderSizeService::start(const QString &path)
{
    cancel();

    m_token = std::make_shared<CancelToken>();
    const CancelTokenPtr token = m_token;
    const quint64 generation = ++m_generation;
    m_running = true;

    m_pool.start([this, path, token, generation] {
        const FolderSize::Totals totals = FolderSize::compute(
            path, *token, [this, generation](const FolderSize::Totals &partial) {
                QMetaObject::invokeMethod(
                    this,
                    [this, generation, partial] {
                        if (generation == m_generation)
                            emit progress(partial.bytes, partial.onDisk, partial.files, partial.folders);
                    },
                    Qt::QueuedConnection);
            });

        if (token->isCancelled())
            return;

        QMetaObject::invokeMethod(
            this,
            [this, generation, totals] {
                if (generation != m_generation)
                    return;
                m_running = false;
                emit finished(totals.bytes, totals.onDisk, totals.files, totals.folders);
            },
            Qt::QueuedConnection);
    });
}

void FolderSizeService::cancel()
{
    m_token->cancel();
    ++m_generation;
    m_running = false;
}
