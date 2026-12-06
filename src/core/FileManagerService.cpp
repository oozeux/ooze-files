#include "core/FileManagerService.h"

#include <QDBusConnection>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QSet>

Q_LOGGING_CATEGORY(lcFileManager, "ooze.files.filemanager")

namespace {
const QString kService = QStringLiteral("org.freedesktop.FileManager1");
const QString kPath = QStringLiteral("/org/freedesktop/FileManager1");

QUrl parseUri(const QString &uri)
{
    const QString trimmed = uri.trimmed();
    if (trimmed.isEmpty())
        return {};

    if (trimmed.startsWith(QLatin1Char('/')))
        return QUrl::fromLocalFile(trimmed);

    const QUrl url(trimmed, QUrl::StrictMode);
    if (!url.isValid() || url.scheme().isEmpty())
        return {};

    return url;
}

QString folderKey(const QUrl &folder)
{
    return folder.adjusted(QUrl::StripTrailingSlash | QUrl::NormalizePathSegments).toString();
}

void appendUnique(QList<FileManagerService::Location> &locations, QSet<QString> &seen,
                  const FileManagerService::Location &location)
{
    if (locations.size() >= FileManagerService::kMaxLocations)
        return;

    if (seen.contains(folderKey(location.folder)))
        return;

    seen.insert(folderKey(location.folder));
    locations.append(location);
}
}

FileManagerService::FileManagerService(QObject *parent)
    : QObject(parent)
{
}

QString FileManagerService::serviceName()
{
    return kService;
}

QString FileManagerService::objectPath()
{
    return kPath;
}

bool FileManagerService::registerOnBus()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        qCWarning(lcFileManager) << "No hay bus de sesión; FileManager1 no se exporta";
        return false;
    }

    if (!bus.registerObject(kPath, this, QDBusConnection::ExportAllSlots)) {
        qCWarning(lcFileManager) << "No se pudo exportar" << kPath;
        return false;
    }

    if (!bus.registerService(kService)) {
        bus.unregisterObject(kPath);
        qCInfo(lcFileManager) << kService << "ya tiene otro propietario; no se reemplaza";
        return false;
    }

    m_registered = true;
    return true;
}

QList<FileManagerService::Location> FileManagerService::locationsForFolders(const QStringList &uris)
{
    QList<Location> locations;
    QSet<QString> seen;

    for (const QString &uri : uris) {
        const QUrl url = parseUri(uri);
        if (!url.isValid())
            continue;

        if (!url.isLocalFile()) {
            appendUnique(locations, seen, {url, QString()});
            continue;
        }

        const QFileInfo info(url.toLocalFile());
        if (info.isDir()) {
            appendUnique(locations, seen,
                         {QUrl::fromLocalFile(info.absoluteFilePath()), QString()});
        } else if (info.exists()) {
            appendUnique(locations, seen,
                         {QUrl::fromLocalFile(info.absolutePath()), info.fileName()});
        }
    }

    return locations;
}

QList<FileManagerService::Location> FileManagerService::locationsForItems(const QStringList &uris)
{
    QList<Location> locations;
    QSet<QString> seen;

    for (const QString &uri : uris) {
        const QUrl url = parseUri(uri);
        if (!url.isValid())
            continue;

        if (!url.isLocalFile()) {
            appendUnique(locations, seen, {url, QString()});
            continue;
        }

        const QFileInfo info(url.toLocalFile());
        if (!info.exists())
            continue;

        if (info.isRoot()) {
            appendUnique(locations, seen, {QUrl::fromLocalFile(info.absoluteFilePath()), QString()});
            continue;
        }

        appendUnique(locations, seen,
                     {QUrl::fromLocalFile(info.absolutePath()), info.fileName()});
    }

    return locations;
}

void FileManagerService::ShowFolders(const QStringList &uris, const QString &startupId)
{
    Q_UNUSED(startupId)
    emitAll(locationsForFolders(uris));
}

void FileManagerService::ShowItems(const QStringList &uris, const QString &startupId)
{
    Q_UNUSED(startupId)
    emitAll(locationsForItems(uris));
}

void FileManagerService::ShowItemProperties(const QStringList &uris, const QString &startupId)
{
    Q_UNUSED(startupId)
    emitAll(locationsForItems(uris));
}

void FileManagerService::emitAll(const QList<Location> &locations)
{
    for (const Location &location : locations)
        emit locationRequested(location.folder, location.selectName);
}
