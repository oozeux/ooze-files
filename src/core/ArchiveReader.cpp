#include "core/ArchiveReader.h"

#include "core/CancelToken.h"

#include <QCoreApplication>
#include <QList>
#include <QHash>
#include <QMutex>
#include <QMutexLocker>

#include <archive.h>
#include <archive_entry.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <cstring>
#include <list>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ArchiveReader {

namespace {

constexpr int kBlockSize = 64 * 1024;
constexpr std::size_t kCacheSlots = 4;
constexpr std::size_t kMaxEntries = 2000000;

struct ReaderCloser
{
    void operator()(struct archive *handle) const
    {
        if (handle)
            archive_read_free(handle);
    }
};

using ReaderPtr = std::unique_ptr<struct archive, ReaderCloser>;

struct Signature
{
    qint64 size = -1;
    qint64 mtimeNs = 0;

    bool operator==(const Signature &other) const
    {
        return size == other.size && mtimeNs == other.mtimeNs;
    }
};

struct CacheEntry
{
    QByteArray path;
    Signature signature;
    IndexPtr index;
};

QMutex g_cacheMutex;
std::list<CacheEntry> g_cache;
QMutex g_passphraseMutex;
QHash<QByteArray, QByteArray> g_passphrases;
thread_local bool t_needsPassphrase = false;
thread_local bool t_zip = false;
thread_local bool t_hasPassphrase = false;

QString tr(const char *text)
{
    return QCoreApplication::translate("Ooze", text);
}

QString messageFor(struct archive *handle)
{
    const char *text = archive_error_string(handle);
    if (!text || !*text)
        return tr("No se pudo leer el archivo comprimido");

    const QString detail = QString::fromLocal8Bit(text);
    const bool encrypted = detail.contains(QLatin1String("ncrypt"), Qt::CaseInsensitive)
        || detail.contains(QLatin1String("assphrase"), Qt::CaseInsensitive)
        || detail.contains(QLatin1String("assword"), Qt::CaseInsensitive)
        || (t_hasPassphrase && detail.contains(QLatin1String("CRC"), Qt::CaseInsensitive));
    if (encrypted) {
        if (t_zip) {
            t_needsPassphrase = true;
            return tr("Contraseña necesaria o incorrecta");
        }
        return tr("El archivo está cifrado; usa «Extraer aquí» para descomprimirlo con su contraseña");
    }
    if (detail.contains(QLatin1String("nrecognized"), Qt::CaseInsensitive))
        return tr("Formato de archivo comprimido no reconocido");
    return detail;
}

QString errnoText(int code)
{
    return QString::fromLocal8Bit(std::strerror(code));
}

bool signatureOf(const QByteArray &path, Signature *signature, QString *error)
{
    struct stat st {};
    if (::stat(path.constData(), &st) != 0) {
        *error = errnoText(errno);
        return false;
    }
    if (!S_ISREG(st.st_mode)) {
        *error = tr("No es un archivo comprimido conocido");
        return false;
    }

    signature->size = qint64(st.st_size);
    signature->mtimeNs = qint64(st.st_mtim.tv_sec) * 1000000000LL + qint64(st.st_mtim.tv_nsec);
    return true;
}

IndexPtr lookup(const QByteArray &path, const Signature &signature)
{
    QMutexLocker lock(&g_cacheMutex);
    for (auto it = g_cache.begin(); it != g_cache.end(); ++it) {
        if (it->path != path)
            continue;
        if (!(it->signature == signature)) {
            g_cache.erase(it);
            return nullptr;
        }
        g_cache.splice(g_cache.begin(), g_cache, it);
        return g_cache.front().index;
    }
    return nullptr;
}

void store(const QByteArray &path, const Signature &signature, const IndexPtr &index)
{
    QMutexLocker lock(&g_cacheMutex);
    for (auto it = g_cache.begin(); it != g_cache.end(); ++it) {
        if (it->path == path) {
            g_cache.erase(it);
            break;
        }
    }
    g_cache.push_front(CacheEntry{path, signature, index});
    while (g_cache.size() > kCacheSlots)
        g_cache.pop_back();
}

ReaderPtr openReader(const QByteArray &path, QString *error)
{
    ReaderPtr reader(archive_read_new());
    if (!reader) {
        *error = tr("No se pudo iniciar el lector de archivos comprimidos");
        return {};
    }

    archive_read_support_filter_all(reader.get());
    archive_read_support_format_all(reader.get());

    t_needsPassphrase = false;
    t_zip = path.toLower().endsWith(".zip");
    t_hasPassphrase = false;
    if (t_zip) {
        QByteArray passphrase;
        {
            QMutexLocker lock(&g_passphraseMutex);
            passphrase = g_passphrases.value(path);
        }
        if (!passphrase.isEmpty()) {
            archive_read_add_passphrase(reader.get(), passphrase.constData());
            t_hasPassphrase = true;
        }
    }

    if (archive_read_open_filename(reader.get(), path.constData(), kBlockSize) != ARCHIVE_OK) {
        *error = messageFor(reader.get());
        return {};
    }

    return reader;
}

ArchiveIndex::Kind kindOf(struct archive_entry *entry)
{
    const auto type = archive_entry_filetype(entry);
    if (type == AE_IFDIR)
        return ArchiveIndex::Kind::Directory;
    if (type == AE_IFREG)
        return ArchiveIndex::Kind::File;
    if (type == AE_IFLNK)
        return ArchiveIndex::Kind::Symlink;
    return ArchiveIndex::Kind::Other;
}

std::string pathOf(struct archive_entry *entry)
{
    const char *utf8 = archive_entry_pathname_utf8(entry);
    const char *text = utf8 ? utf8 : archive_entry_pathname(entry);
    return text ? std::string(text) : std::string();
}

ArchiveIndex::Raw rawFrom(struct archive_entry *entry)
{
    ArchiveIndex::Raw raw;
    raw.path = pathOf(entry);
    raw.kind = kindOf(entry);
    raw.size = archive_entry_size_is_set(entry) ? qint64(archive_entry_size(entry)) : -1;
    raw.mtime = archive_entry_mtime_is_set(entry) ? qint64(archive_entry_mtime(entry)) : 0;
    raw.mode = std::uint32_t(archive_entry_perm(entry));
    raw.encrypted = archive_entry_is_encrypted(entry) != 0;

    if (raw.kind == ArchiveIndex::Kind::Symlink) {
        const char *target = archive_entry_symlink(entry);
        if (target)
            raw.link = target;
    }

    return raw;
}

bool writeData(struct archive *reader, const QByteArray &path, mode_t mode, qint64 mtime,
               CancelToken *token, qint64 *counter,
               const std::function<void(qint64)> &progress, QString *error)
{
    const int fd = ::open(path.constData(),
                          O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, mode);
    if (fd < 0) {
        *error = errnoText(errno);
        return false;
    }

    const auto fail = [&](const QString &message) {
        ::close(fd);
        ::unlink(path.constData());
        *error = message;
        return false;
    };

    QByteArray buffer(kBlockSize, Qt::Uninitialized);

    for (;;) {
        if (token && token->isCancelled())
            return fail(QString());

        const ssize_t got = archive_read_data(reader, buffer.data(), std::size_t(buffer.size()));
        if (got == 0)
            break;
        if (got < 0)
            return fail(messageFor(reader));

        ssize_t written = 0;
        while (written < got) {
            const ssize_t n = ::write(fd, buffer.constData() + written, std::size_t(got - written));
            if (n < 0) {
                if (errno == EINTR)
                    continue;
                return fail(errnoText(errno));
            }
            written += n;
        }

        if (counter) {
            *counter += qint64(got);
            if (progress)
                progress(*counter);
        }
    }

    if (mtime > 0) {
        struct timespec times[2];
        times[0].tv_sec = time_t(mtime);
        times[0].tv_nsec = 0;
        times[1] = times[0];
        ::futimens(fd, times);
    }

    if (::close(fd) != 0) {
        ::unlink(path.constData());
        *error = errnoText(errno);
        return false;
    }

    return true;
}

bool encryptionBlocked(struct archive_entry *entry, QString *error)
{
    if (archive_entry_is_encrypted(entry) == 0)
        return false;

    if (!t_zip) {
        *error = tr("El archivo está cifrado; usa «Extraer aquí» para descomprimirlo con su contraseña");
        return true;
    }

    if (t_hasPassphrase)
        return false;

    t_needsPassphrase = true;
    *error = tr("Contraseña necesaria o incorrecta");
    return true;
}

bool isSelected(const std::unordered_set<std::string> &members, std::string path)
{
    for (;;) {
        if (members.count(path))
            return true;
        const std::size_t slash = path.rfind('/');
        if (slash == std::string::npos)
            return false;
        path.resize(slash);
    }
}

bool relativeTo(const std::string &base, const std::string &path, std::string *relative)
{
    if (base.empty()) {
        *relative = path;
        return true;
    }
    if (path.size() <= base.size() + 1 || path.compare(0, base.size(), base) != 0
        || path[base.size()] != '/')
        return false;
    *relative = path.substr(base.size() + 1);
    return true;
}

bool makeDirectories(const QByteArray &root, const QByteArray &relative, QString *error)
{
    QByteArray current = root;
    const QList<QByteArray> parts = relative.split('/');
    for (const QByteArray &part : parts) {
        if (part.isEmpty())
            continue;

        current.append('/');
        current.append(part);

        struct stat st {};
        if (::lstat(current.constData(), &st) == 0) {
            if (!S_ISDIR(st.st_mode)) {
                *error = errnoText(ENOTDIR);
                return false;
            }
            continue;
        }

        if (::mkdir(current.constData(), 0755) != 0 && errno != EEXIST) {
            *error = errnoText(errno);
            return false;
        }
    }
    return true;
}

bool parentsArePlain(const QByteArray &root, const QByteArray &relative)
{
    QByteArray current = root;
    const QList<QByteArray> parts = relative.split('/');
    for (qsizetype i = 0; i + 1 < parts.size(); ++i) {
        if (parts.at(i).isEmpty())
            continue;
        current.append('/');
        current.append(parts.at(i));

        struct stat st {};
        if (::lstat(current.constData(), &st) != 0 || !S_ISDIR(st.st_mode))
            return false;
    }
    return true;
}

QByteArray parentOfRelative(const QByteArray &relative)
{
    const qsizetype slash = relative.lastIndexOf('/');
    return slash < 0 ? QByteArray() : relative.left(slash);
}

}

IndexPtr loadIndex(const QByteArray &archivePath, CancelToken *token, QString *error)
{
    QString localError;
    QString *out = error ? error : &localError;
    out->clear();

    Signature signature;
    if (!signatureOf(archivePath, &signature, out))
        return nullptr;

    if (IndexPtr cached = lookup(archivePath, signature))
        return cached;

    ReaderPtr reader = openReader(archivePath, out);
    if (!reader)
        return nullptr;

    auto index = std::make_shared<ArchiveIndex::Index>();
    struct archive_entry *entry = nullptr;
    qint64 counter = 0;

    for (;;) {
        if ((counter++ % 64) == 0 && token && token->isCancelled()) {
            out->clear();
            return nullptr;
        }

        const int status = archive_read_next_header(reader.get(), &entry);
        if (status == ARCHIVE_EOF)
            break;
        if (status != ARCHIVE_OK && status != ARCHIVE_WARN) {
            *out = messageFor(reader.get());
            return nullptr;
        }

        if (index->size() >= kMaxEntries) {
            *out = tr("El archivo comprimido tiene demasiados elementos");
            return nullptr;
        }

        index->add(rawFrom(entry));
    }

    IndexPtr result = index;
    store(archivePath, signature, result);
    return result;
}

void setPassphrase(const QByteArray &archivePath, const QString &passphrase)
{
    QMutexLocker lock(&g_passphraseMutex);
    if (passphrase.isEmpty())
        g_passphrases.remove(archivePath);
    else
        g_passphrases.insert(archivePath, passphrase.toUtf8());
}

bool takePassphraseRequest()
{
    const bool value = t_needsPassphrase;
    t_needsPassphrase = false;
    return value;
}

void forget(const QByteArray &archivePath)
{
    QMutexLocker lock(&g_cacheMutex);
    for (auto it = g_cache.begin(); it != g_cache.end(); ++it) {
        if (it->path == archivePath) {
            g_cache.erase(it);
            return;
        }
    }
}

qint64 totalSize(const ArchiveIndex::Index &index, const QVector<QByteArray> &members)
{
    std::unordered_set<std::string> wanted;
    for (const QByteArray &member : members)
        wanted.insert(toStd(member));

    qint64 total = 0;
    for (const ArchiveIndex::Node &node : index.nodes()) {
        if (node.kind != ArchiveIndex::Kind::File || node.size < 0)
            continue;
        if (isSelected(wanted, node.path))
            total += node.size;
    }
    return total;
}

bool extractMembers(const ExtractRequest &request, CancelToken *token,
                    const std::function<void(qint64)> &progress, int *skipped, QString *error)
{
    QString localError;
    QString *out = error ? error : &localError;
    out->clear();
    int localSkipped = 0;
    int *skippedOut = skipped ? skipped : &localSkipped;
    *skippedOut = 0;

    std::unordered_set<std::string> wanted;
    for (const QByteArray &member : request.members)
        wanted.insert(toStd(member));
    if (wanted.empty()) {
        *out = tr("No hay nada que extraer");
        return false;
    }

    const std::string base = toStd(request.base);

    ReaderPtr reader = openReader(request.archivePath, out);
    if (!reader)
        return false;

    std::vector<std::pair<QByteArray, QByteArray>> symlinks;
    std::vector<std::pair<QByteArray, QByteArray>> hardlinks;
    qint64 counter = 0;
    struct archive_entry *entry = nullptr;

    for (;;) {
        if (token && token->isCancelled()) {
            out->clear();
            return false;
        }

        const int status = archive_read_next_header(reader.get(), &entry);
        if (status == ARCHIVE_EOF)
            break;
        if (status != ARCHIVE_OK && status != ARCHIVE_WARN) {
            *out = messageFor(reader.get());
            return false;
        }

        std::string path;
        if (!ArchiveIndex::normalize(pathOf(entry), &path) || !isSelected(wanted, path))
            continue;

        std::string relativeText;
        if (!relativeTo(base, path, &relativeText))
            continue;

        if (encryptionBlocked(entry, out))
            return false;

        const QByteArray relative = fromStd(relativeText);
        const QByteArray target = request.destination + '/' + relative;
        const ArchiveIndex::Kind kind = kindOf(entry);

        if (kind == ArchiveIndex::Kind::Directory) {
            if (!makeDirectories(request.destination, relative, out))
                return false;
            continue;
        }

        if (kind == ArchiveIndex::Kind::Symlink) {
            const char *link = archive_entry_symlink(entry);
            if (link)
                symlinks.emplace_back(relative, QByteArray(link));
            else
                ++*skippedOut;
            continue;
        }

        if (kind != ArchiveIndex::Kind::File) {
            ++*skippedOut;
            continue;
        }

        if (const char *hard = archive_entry_hardlink(entry)) {
            std::string hardPath;
            std::string hardRelative;
            if (ArchiveIndex::normalize(hard, &hardPath) && relativeTo(base, hardPath, &hardRelative))
                hardlinks.emplace_back(relative, fromStd(hardRelative));
            else
                ++*skippedOut;
            continue;
        }

        if (!makeDirectories(request.destination, parentOfRelative(relative), out))
            return false;

        struct stat existing {};
        if (::lstat(target.constData(), &existing) == 0 && !S_ISDIR(existing.st_mode))
            ::unlink(target.constData());

        mode_t mode = mode_t(archive_entry_perm(entry)) & 0777;
        if (mode == 0)
            mode = 0644;
        mode |= 0400;

        const qint64 mtime = archive_entry_mtime_is_set(entry) ? qint64(archive_entry_mtime(entry)) : 0;
        if (!writeData(reader.get(), target, mode, mtime, token, &counter, progress, out))
            return false;
    }

    for (const auto &link : hardlinks) {
        if (!parentsArePlain(request.destination, link.first))
            continue;
        const QByteArray from = request.destination + '/' + link.second;
        const QByteArray to = request.destination + '/' + link.first;
        if (::link(from.constData(), to.constData()) != 0)
            ++*skippedOut;
    }

    for (const auto &link : symlinks) {
        if (!parentsArePlain(request.destination, link.first)) {
            ++*skippedOut;
            continue;
        }
        const QByteArray to = request.destination + '/' + link.first;
        if (::symlink(link.second.constData(), to.constData()) != 0)
            ++*skippedOut;
    }

    return true;
}

bool extractFile(const QByteArray &archivePath, const QByteArray &member,
                 const QByteArray &destinationFile, CancelToken *token, QString *error)
{
    QString localError;
    QString *out = error ? error : &localError;
    out->clear();

    ReaderPtr reader = openReader(archivePath, out);
    if (!reader)
        return false;

    const std::string wanted = toStd(member);
    const QByteArray partial = destinationFile + ".part";
    ::unlink(partial.constData());

    struct archive_entry *entry = nullptr;
    for (;;) {
        if (token && token->isCancelled()) {
            out->clear();
            return false;
        }

        const int status = archive_read_next_header(reader.get(), &entry);
        if (status == ARCHIVE_EOF) {
            *out = tr("El elemento ya no está en el archivo comprimido");
            return false;
        }
        if (status != ARCHIVE_OK && status != ARCHIVE_WARN) {
            *out = messageFor(reader.get());
            return false;
        }

        std::string path;
        if (!ArchiveIndex::normalize(pathOf(entry), &path) || path != wanted)
            continue;

        if (kindOf(entry) != ArchiveIndex::Kind::File) {
            *out = tr("Este elemento no es un archivo regular");
            return false;
        }

        if (encryptionBlocked(entry, out))
            return false;

        if (!writeData(reader.get(), partial, 0400, 0, token, nullptr, {}, out))
            return false;

        if (::rename(partial.constData(), destinationFile.constData()) != 0) {
            *out = errnoText(errno);
            ::unlink(partial.constData());
            return false;
        }
        return true;
    }
}

}
