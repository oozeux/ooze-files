#include "core/ArchiveOpener.h"

#include "core/ArchiveReader.h"
#include "core/PathUtils.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QRunnable>
#include <QStandardPaths>

#include <fcntl.h>
#include <sys/stat.h>

#include <utility>

namespace {
constexpr int kStaleDays = 3;

QString translated(const char *text)
{
    return QCoreApplication::translate("Ooze", text);
}

class OpenTask : public QRunnable
{
public:
    OpenTask(ArchiveOpener *owner, QUrl member, quint64 serial, CancelTokenPtr token)
        : m_owner(owner)
        , m_member(std::move(member))
        , m_serial(serial)
        , m_token(std::move(token))
    {
        setAutoDelete(true);
    }

    void run() override
    {
        QString error;
        const QString path = extract(&error);
        const bool cancelled = m_token->isCancelled();
        const bool needs = ArchiveReader::takePassphraseRequest();
        ArchiveOpener *owner = m_owner;
        const quint64 serial = m_serial;

        QMetaObject::invokeMethod(
            owner,
            [owner, serial, path, error, cancelled, needs] {
                owner->finishTask(serial, path, error, cancelled, needs);
            },
            Qt::QueuedConnection);
    }

private:
    QString extract(QString *error)
    {
        QByteArray archivePath;
        QByteArray inner;
        if (!PathUtils::parseArchiveUrl(m_member, &archivePath, &inner) || inner.isEmpty()) {
            *error = translated("La ruta no es válida");
            return {};
        }

        const ArchiveReader::IndexPtr index = ArchiveReader::loadIndex(archivePath, m_token.get(), error);
        if (!index)
            return {};

        const ArchiveIndex::Node *node = index->find(ArchiveReader::toStd(inner));
        if (!node) {
            *error = translated("El elemento ya no está en el archivo comprimido");
            return {};
        }
        if (node->kind == ArchiveIndex::Kind::Symlink) {
            *error = translated("No se pueden abrir enlaces simbólicos dentro de un archivo comprimido");
            return {};
        }
        if (node->kind != ArchiveIndex::Kind::File) {
            *error = translated("Este elemento no es un archivo regular");
            return {};
        }

        const QFileInfo info(QString::fromLocal8Bit(archivePath));
        const QByteArray key = QCryptographicHash::hash(
            archivePath + '|' + QByteArray::number(info.size()) + '|'
                + QByteArray::number(info.lastModified().toMSecsSinceEpoch()),
            QCryptographicHash::Sha1).toHex().left(16);

        const QString root = ArchiveOpener::cacheRoot() + QLatin1Char('/') + QString::fromLatin1(key);
        const QString destination = root + QLatin1Char('/') + QString::fromLocal8Bit(inner);
        const QFileInfo destinationInfo(destination);

        if (!QDir().mkpath(destinationInfo.absolutePath())) {
            *error = translated("No se pudo crear la carpeta temporal");
            return {};
        }
        QFile::setPermissions(root, QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner);
        ::utimensat(AT_FDCWD, QFile::encodeName(root).constData(), nullptr, 0);

        if (destinationInfo.isFile() && node->size >= 0 && destinationInfo.size() == node->size)
            return destination;

        QFile::remove(destination);
        if (!ArchiveReader::extractFile(archivePath, inner, QFile::encodeName(destination), m_token.get(), error))
            return {};

        return destination;
    }

    ArchiveOpener *m_owner = nullptr;
    QUrl m_member;
    quint64 m_serial = 0;
    CancelTokenPtr m_token;
};
}

ArchiveOpener::ArchiveOpener(QObject *parent)
    : QObject(parent)
{
    m_pool.setMaxThreadCount(1);
    m_pool.setObjectName(QStringLiteral("ooze-files-archive-open"));
}

ArchiveOpener::~ArchiveOpener()
{
    if (m_token)
        m_token->cancel();
    m_pool.waitForDone();
}

QString ArchiveOpener::cacheRoot()
{
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation)
        + QStringLiteral("/archive-open");
}

void ArchiveOpener::cleanStale()
{
    const QDir root(cacheRoot());
    if (!root.exists())
        return;

    const QDateTime limit = QDateTime::currentDateTime().addDays(-kStaleDays);
    const QFileInfoList entries = root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &entry : entries) {
        if (entry.lastModified() < limit)
            QDir(entry.absoluteFilePath()).removeRecursively();
    }
}

void ArchiveOpener::open(const QUrl &member)
{
    if (m_token)
        m_token->cancel();

    m_token = std::make_shared<CancelToken>();
    ++m_serial;
    m_busy = true;
    m_member = member;

    QByteArray inner;
    PathUtils::parseArchiveUrl(member, nullptr, &inner);
    const qsizetype slash = inner.lastIndexOf('/');
    emit started(PathUtils::displayName(slash < 0 ? inner : inner.mid(slash + 1)));

    m_pool.start(new OpenTask(this, member, m_serial, m_token));
}

void ArchiveOpener::finishTask(quint64 serial, const QString &path, const QString &error,
                               bool cancelled, bool needsPassphrase)
{
    if (serial != m_serial)
        return;

    m_busy = false;
    if (cancelled)
        return;

    if (needsPassphrase) {
        emit passphraseRequired(m_member);
        return;
    }

    if (path.isEmpty()) {
        emit failed(error.isEmpty() ? translated("No se pudo abrir el archivo") : error);
        return;
    }

    emit ready(path);
}

void ArchiveOpener::cancel()
{
    if (m_token)
        m_token->cancel();
    ++m_serial;
    m_busy = false;
}
