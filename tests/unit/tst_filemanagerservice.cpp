#include "core/FileManagerService.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using Location = FileManagerService::Location;

class TestFileManagerService : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void foldersResolveDirectories();
    void foldersTreatFilesAsSelection();
    void foldersSkipMissingAndInvalid();
    void foldersCollapseDuplicates();
    void foldersAcceptPlainAbsolutePaths();
    void foldersAreCapped();
    void itemsSelectEntryInParent();
    void itemsSelectDirectoryInParent();
    void itemsCollapseSameFolder();
    void itemsOfRootOpenRoot();
    void itemsSkipMissing();
    void remoteUrlsPassThrough();
    void exposedOnSessionBus();
    void doesNotReplaceExistingOwner();

private:
    QTemporaryDir m_root;

    QString path(const QString &relative) const { return m_root.filePath(relative); }
    QString uri(const QString &relative) const { return QUrl::fromLocalFile(path(relative)).toString(); }
    QUrl url(const QString &relative) const { return QUrl::fromLocalFile(path(relative)); }
};

void TestFileManagerService::initTestCase()
{
    QVERIFY(m_root.isValid());
    QVERIFY(QDir().mkpath(path(QStringLiteral("docs"))));
    QVERIFY(QDir().mkpath(path(QStringLiteral("docs/sub"))));
    QVERIFY(QDir().mkpath(path(QStringLiteral("music"))));

    for (const QString &name : {QStringLiteral("docs/a.txt"), QStringLiteral("docs/b.txt"),
                                QStringLiteral("music/song.ogg")}) {
        QFile file(path(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("x");
    }
}

void TestFileManagerService::foldersResolveDirectories()
{
    const QList<Location> result = FileManagerService::locationsForFolders(
        {uri(QStringLiteral("docs")), uri(QStringLiteral("music"))});

    QCOMPARE(result.size(), 2);
    QCOMPARE(result.at(0), (Location{url(QStringLiteral("docs")), QString()}));
    QCOMPARE(result.at(1), (Location{url(QStringLiteral("music")), QString()}));
}

void TestFileManagerService::foldersTreatFilesAsSelection()
{
    const QList<Location> result =
        FileManagerService::locationsForFolders({uri(QStringLiteral("docs/a.txt"))});

    QCOMPARE(result.size(), 1);
    QCOMPARE(result.at(0), (Location{url(QStringLiteral("docs")), QStringLiteral("a.txt")}));
}

void TestFileManagerService::foldersSkipMissingAndInvalid()
{
    const QList<Location> result = FileManagerService::locationsForFolders(
        {QString(), QStringLiteral("   "), QStringLiteral("sin-esquema"),
         uri(QStringLiteral("no-existe")), uri(QStringLiteral("docs"))});

    QCOMPARE(result.size(), 1);
    QCOMPARE(result.at(0).folder, url(QStringLiteral("docs")));
}

void TestFileManagerService::foldersCollapseDuplicates()
{
    const QList<Location> result = FileManagerService::locationsForFolders(
        {uri(QStringLiteral("docs")), uri(QStringLiteral("docs")) + QLatin1Char('/')});

    QCOMPARE(result.size(), 1);
}

void TestFileManagerService::foldersAcceptPlainAbsolutePaths()
{
    const QList<Location> result =
        FileManagerService::locationsForFolders({path(QStringLiteral("music"))});

    QCOMPARE(result.size(), 1);
    QCOMPARE(result.at(0).folder, url(QStringLiteral("music")));
}

void TestFileManagerService::foldersAreCapped()
{
    QStringList uris;
    for (int i = 0; i < FileManagerService::kMaxLocations + 8; ++i) {
        const QString name = QStringLiteral("many/d%1").arg(i);
        QVERIFY(QDir().mkpath(path(name)));
        uris.append(uri(name));
    }

    QCOMPARE(FileManagerService::locationsForFolders(uris).size(),
             FileManagerService::kMaxLocations);
}

void TestFileManagerService::itemsSelectEntryInParent()
{
    const QList<Location> result =
        FileManagerService::locationsForItems({uri(QStringLiteral("music/song.ogg"))});

    QCOMPARE(result.size(), 1);
    QCOMPARE(result.at(0),
             (Location{url(QStringLiteral("music")), QStringLiteral("song.ogg")}));
}

void TestFileManagerService::itemsSelectDirectoryInParent()
{
    const QList<Location> result =
        FileManagerService::locationsForItems({uri(QStringLiteral("docs/sub"))});

    QCOMPARE(result.size(), 1);
    QCOMPARE(result.at(0), (Location{url(QStringLiteral("docs")), QStringLiteral("sub")}));
}

void TestFileManagerService::itemsCollapseSameFolder()
{
    const QList<Location> result = FileManagerService::locationsForItems(
        {uri(QStringLiteral("docs/a.txt")), uri(QStringLiteral("docs/b.txt")),
         uri(QStringLiteral("music/song.ogg"))});

    QCOMPARE(result.size(), 2);
    QCOMPARE(result.at(0), (Location{url(QStringLiteral("docs")), QStringLiteral("a.txt")}));
    QCOMPARE(result.at(1).folder, url(QStringLiteral("music")));
}

void TestFileManagerService::itemsOfRootOpenRoot()
{
    const QList<Location> result =
        FileManagerService::locationsForItems({QStringLiteral("file:///")});

    QCOMPARE(result.size(), 1);
    QCOMPARE(result.at(0), (Location{QUrl::fromLocalFile(QStringLiteral("/")), QString()}));
}

void TestFileManagerService::itemsSkipMissing()
{
    QVERIFY(FileManagerService::locationsForItems({uri(QStringLiteral("docs/fantasma.txt"))}).isEmpty());
}

void TestFileManagerService::remoteUrlsPassThrough()
{
    const QUrl remote(QStringLiteral("sftp://host/home/ana"));
    const QList<Location> folders =
        FileManagerService::locationsForFolders({remote.toString()});
    const QList<Location> items = FileManagerService::locationsForItems({remote.toString()});

    QCOMPARE(folders.size(), 1);
    QCOMPARE(folders.at(0), (Location{remote, QString()}));
    QCOMPARE(items.size(), 1);
    QCOMPARE(items.at(0), (Location{remote, QString()}));
}

void TestFileManagerService::exposedOnSessionBus()
{
    if (!QDBusConnection::sessionBus().isConnected())
        QSKIP("no hay bus de sesión");

    FileManagerService service;
    if (!service.registerOnBus())
        QSKIP("org.freedesktop.FileManager1 pertenece a otro proceso");

    QCOMPARE(service.isRegistered(), true);

    QDBusConnection client =
        QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("tst-client"));
    QVERIFY(client.isConnected());

    QSignalSpy spy(&service, &FileManagerService::locationRequested);

    QDBusMessage message = QDBusMessage::createMethodCall(
        FileManagerService::serviceName(), FileManagerService::objectPath(),
        QStringLiteral("org.freedesktop.FileManager1"), QStringLiteral("ShowItems"));
    message << QStringList{uri(QStringLiteral("docs/a.txt"))} << QStringLiteral("test");
    client.asyncCall(message);

    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.count(), 1);
    QCOMPARE(spy.at(0).at(0).toUrl(), url(QStringLiteral("docs")));
    QCOMPARE(spy.at(0).at(1).toString(), QStringLiteral("a.txt"));

    spy.clear();
    QDBusMessage folders = QDBusMessage::createMethodCall(
        FileManagerService::serviceName(), FileManagerService::objectPath(),
        QStringLiteral("org.freedesktop.FileManager1"), QStringLiteral("ShowFolders"));
    folders << QStringList{uri(QStringLiteral("music"))} << QString();
    client.asyncCall(folders);

    QVERIFY(spy.wait(5000));
    QCOMPARE(spy.at(0).at(0).toUrl(), url(QStringLiteral("music")));
    QVERIFY(spy.at(0).at(1).toString().isEmpty());

    QDBusConnection::disconnectFromBus(QStringLiteral("tst-client"));
}

void TestFileManagerService::doesNotReplaceExistingOwner()
{
    if (!QDBusConnection::sessionBus().isConnected())
        QSKIP("no hay bus de sesión");

    FileManagerService first;
    if (!first.registerOnBus())
        QSKIP("org.freedesktop.FileManager1 pertenece a otro proceso");

    FileManagerService second;
    QCOMPARE(second.registerOnBus(), false);
    QCOMPARE(second.isRegistered(), false);
    QCOMPARE(first.isRegistered(), true);
}

QTEST_MAIN(TestFileManagerService)
#include "tst_filemanagerservice.moc"
