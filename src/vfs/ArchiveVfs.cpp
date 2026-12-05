#include "vfs/ArchiveVfs.h"

#include "core/ArchiveReader.h"
#include "core/CancelToken.h"
#include "core/PathUtils.h"

#include <QCoreApplication>
#include <QMimeDatabase>
#include <QMimeType>

namespace {
constexpr int kBatchSize = 500;

VfsError makeError(VfsError::Code code, const QUrl &url, const QString &message)
{
    VfsError error;
    error.code = code;
    error.url = url;
    error.message = message;
    return error;
}

EntryKind entryKind(ArchiveIndex::Kind kind)
{
    switch (kind) {
    case ArchiveIndex::Kind::Directory:
        return EntryKind::Directory;
    case ArchiveIndex::Kind::Symlink:
        return EntryKind::Symlink;
    case ArchiveIndex::Kind::File:
        return EntryKind::File;
    default:
        return EntryKind::Unknown;
    }
}

VfsEntry makeEntry(const QByteArray &archivePath, const ArchiveIndex::Node &node,
                   const QMimeDatabase &mimeDb)
{
    const QByteArray name = ArchiveReader::fromStd(node.name);
    const QByteArray inner = ArchiveReader::fromStd(node.path);

    VfsEntry entry;
    entry.id = name;
    entry.path = archivePath + "!/" + inner;
    entry.url = PathUtils::archiveUrl(archivePath, inner);
    entry.displayName = PathUtils::displayName(name);
    entry.kind = entryKind(node.kind);
    entry.flags = FlagPreStatted | FlagReadable;

    if (name.startsWith('.'))
        entry.flags |= FlagHidden;
    if (node.encrypted)
        entry.flags |= FlagEncrypted;

    if (node.mtime > 0)
        entry.modified = QDateTime::fromSecsSinceEpoch(node.mtime);

    const qsizetype dot = name.lastIndexOf('.');
    if (dot > 0 && dot < name.size() - 1)
        entry.suffix = QString::fromLatin1(name.mid(dot + 1).toLower());

    if (node.kind == ArchiveIndex::Kind::Directory) {
        entry.size = -1;
        entry.mimeType = QStringLiteral("inode/directory");
        entry.iconName = QStringLiteral("folder");
        return entry;
    }

    entry.size = node.size;
    if ((node.mode & 0111) != 0 && node.kind == ArchiveIndex::Kind::File)
        entry.flags |= FlagExecutable;

    if (node.kind == ArchiveIndex::Kind::Other) {
        entry.iconName = QStringLiteral("application-x-special-desktop");
        return entry;
    }

    const QMimeType mime = mimeDb.mimeTypeForFile(entry.displayName, QMimeDatabase::MatchExtension);
    entry.mimeType = mime.name();
    entry.iconName = mime.iconName().isEmpty() ? QStringLiteral("text-x-generic") : mime.iconName();
    return entry;
}

bool resolve(const QUrl &url, QByteArray *archivePath, QByteArray *inner)
{
    return PathUtils::parseArchiveUrl(url, archivePath, inner);
}
}

ArchiveVfs::ArchiveVfs(QObject *parent)
    : VfsBackend(parent)
{
}

QString ArchiveVfs::scheme() const
{
    return QStringLiteral("archive");
}

VfsCapabilities ArchiveVfs::capabilities(const QUrl &) const
{
    VfsCapabilities caps;
    caps.canList = true;
    caps.canRead = true;
    return caps;
}

void ArchiveVfs::list(const QUrl &dir, const ListCallback &callback, CancelToken &token)
{
    QByteArray archivePath;
    QByteArray inner;
    if (!resolve(dir, &archivePath, &inner)) {
        callback({}, VfsError::fromErrno(ENOENT, dir));
        return;
    }

    QString message;
    const ArchiveReader::IndexPtr index = ArchiveReader::loadIndex(archivePath, &token, &message);
    if (!index) {
        if (token.isCancelled()) {
            callback({}, makeError(VfsError::Cancelled, dir, QString()));
            return;
        }
        callback({}, makeError(VfsError::IoError, dir, message));
        return;
    }

    const std::string key = ArchiveReader::toStd(inner);
    if (!inner.isEmpty()) {
        const ArchiveIndex::Node *node = index->find(key);
        if (!node) {
            callback({}, VfsError::fromErrno(ENOENT, dir));
            return;
        }
        if (node->kind != ArchiveIndex::Kind::Directory) {
            callback({}, VfsError::fromErrno(ENOTDIR, dir));
            return;
        }
    }

    const QMimeDatabase mimeDb;
    const std::vector<int> *children = index->children(key);

    QVector<VfsEntry> batch;
    batch.reserve(kBatchSize);

    if (children) {
        qint64 counter = 0;
        for (const int child : *children) {
            if ((counter++ % 64) == 0 && token.isCancelled()) {
                callback({}, makeError(VfsError::Cancelled, dir, QString()));
                return;
            }

            batch.append(makeEntry(archivePath, index->nodes()[std::size_t(child)], mimeDb));
            if (batch.size() >= kBatchSize) {
                callback(std::move(batch), {});
                batch = QVector<VfsEntry>();
                batch.reserve(kBatchSize);
            }
        }
    }

    if (!batch.isEmpty())
        callback(std::move(batch), {});

    callback({}, {});
}

VfsEntry ArchiveVfs::stat(const QUrl &url, VfsError *error)
{
    if (error)
        *error = {};

    QByteArray archivePath;
    QByteArray inner;
    if (!resolve(url, &archivePath, &inner)) {
        if (error)
            *error = VfsError::fromErrno(ENOENT, url);
        return {};
    }

    QString message;
    const ArchiveReader::IndexPtr index = ArchiveReader::loadIndex(archivePath, nullptr, &message);
    if (!index) {
        if (error)
            *error = makeError(VfsError::IoError, url, message);
        return {};
    }

    if (inner.isEmpty())
        return {};

    const ArchiveIndex::Node *node = index->find(ArchiveReader::toStd(inner));
    if (!node) {
        if (error)
            *error = VfsError::fromErrno(ENOENT, url);
        return {};
    }

    return makeEntry(archivePath, *node, QMimeDatabase());
}

bool ArchiveVfs::exists(const QUrl &url)
{
    QByteArray archivePath;
    QByteArray inner;
    if (!resolve(url, &archivePath, &inner))
        return false;

    QString message;
    const ArchiveReader::IndexPtr index = ArchiveReader::loadIndex(archivePath, nullptr, &message);
    if (!index)
        return false;

    return inner.isEmpty() || index->find(ArchiveReader::toStd(inner)) != nullptr;
}
