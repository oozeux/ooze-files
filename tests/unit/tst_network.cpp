#include "core/NetworkLocations.h"

#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class TestNetwork : public QObject
{
    Q_OBJECT

private slots:
    void normalizesCommonForms();
    void rejectsInvalidInput();
    void keysIgnoreUserAndTrailingSlash();
    void subPathsFollowTheMountedRoot();
    void parsesMountDirectoryNames();
    void rebuildsUrlsFromMounts();
    void answersDependOnProtocol();
    void namesLocations();
    void serviceListsOnlyNetworkMounts();
    void parsesDiscoveryOutput();
    void secretAttributesNeverContainThePassword();
};

void TestNetwork::normalizesCommonForms()
{
    QCOMPARE(Network::normalizeUrl(QStringLiteral("smb://NAS/Media/")), QStringLiteral("smb://nas/Media"));
    QCOMPARE(Network::normalizeUrl(QStringLiteral("//nas/media")), QStringLiteral("smb://nas/media"));
    QCOMPARE(Network::normalizeUrl(QStringLiteral("\\\\nas\\media")), QStringLiteral("smb://nas/media"));
    QCOMPARE(Network::normalizeUrl(QStringLiteral("nas:/export/data")), QStringLiteral("nfs://nas/export/data"));
    QCOMPARE(Network::normalizeUrl(QStringLiteral("ssh://me@srv")), QStringLiteral("sftp://me@srv"));
    QCOMPARE(Network::normalizeUrl(QStringLiteral("  webdavs://cloud.example/remote.php/dav  ")),
             QStringLiteral("davs://cloud.example/remote.php/dav"));
    QCOMPARE(Network::normalizeUrl(QStringLiteral("ftp://files.example/")), QStringLiteral("ftp://files.example"));
}

void TestNetwork::rejectsInvalidInput()
{
    QString error;
    QVERIFY(Network::normalizeUrl(QString(), &error).isEmpty());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(Network::normalizeUrl(QStringLiteral("servidor"), &error).isEmpty());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(Network::normalizeUrl(QStringLiteral("http://example.com"), &error).isEmpty());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(Network::normalizeUrl(QStringLiteral("smb://user:secret@nas/media"), &error).isEmpty());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(Network::normalizeUrl(QStringLiteral("smb:///media"), &error).isEmpty());
    QVERIFY(!error.isEmpty());
}

void TestNetwork::keysIgnoreUserAndTrailingSlash()
{
    QCOMPARE(Network::keyOf(QStringLiteral("smb://me@NAS/Media/")), QStringLiteral("smb://nas/media"));
    QCOMPARE(Network::keyOf(QStringLiteral("smb://nas/media/fotos")), QStringLiteral("smb://nas/media"));
    QCOMPARE(Network::keyOf(QStringLiteral("sftp://me@srv/home/me")), QStringLiteral("sftp://srv"));
    QCOMPARE(Network::keyOf(QStringLiteral("dav://cloud/remote.php/webdav/")),
             QStringLiteral("dav://cloud/remote.php/webdav"));
}

void TestNetwork::subPathsFollowTheMountedRoot()
{
    QCOMPARE(Network::subPathOf(QStringLiteral("smb://nas/media")), QString());
    QCOMPARE(Network::subPathOf(QStringLiteral("smb://nas/media/fotos/2026")), QStringLiteral("/fotos/2026"));
    QCOMPARE(Network::subPathOf(QStringLiteral("sftp://srv/home/me")), QStringLiteral("/home/me"));
    QCOMPARE(Network::subPathOf(QStringLiteral("dav://cloud/remote.php/webdav")), QString());
}

void TestNetwork::parsesMountDirectoryNames()
{
    const auto share = Network::parseMountDirName(QStringLiteral("smb-share:server=NAS,share=media"));
    QVERIFY(share);
    QCOMPARE(share->scheme, QStringLiteral("smb"));
    QCOMPARE(share->host, QStringLiteral("nas"));
    QCOMPARE(share->share, QStringLiteral("media"));

    const auto sftp = Network::parseMountDirName(QStringLiteral("sftp:host=192.168.1.5,user=me"));
    QVERIFY(sftp);
    QCOMPARE(sftp->scheme, QStringLiteral("sftp"));
    QCOMPARE(sftp->user, QStringLiteral("me"));

    const auto dav = Network::parseMountDirName(
        QStringLiteral("dav:host=cloud.example,ssl=true,prefix=%2Fremote.php%2Fwebdav"));
    QVERIFY(dav);
    QCOMPARE(dav->scheme, QStringLiteral("davs"));
    QCOMPARE(dav->prefix, QStringLiteral("/remote.php/webdav"));

    QVERIFY(!Network::parseMountDirName(QStringLiteral("mtp:host=phone")));
    QVERIFY(!Network::parseMountDirName(QStringLiteral("sftp")));
    QVERIFY(!Network::parseMountDirName(QStringLiteral("sftp:user=me")));
}

void TestNetwork::rebuildsUrlsFromMounts()
{
    const auto share = Network::parseMountDirName(QStringLiteral("smb-share:server=nas,share=media,user=me"));
    QVERIFY(share);
    QCOMPARE(share->url(), QStringLiteral("smb://me@nas/media"));
    QCOMPARE(share->key(), QStringLiteral("smb://nas/media"));

    const auto dav = Network::parseMountDirName(
        QStringLiteral("dav:host=cloud,ssl=false,prefix=%2Fwebdav"));
    QVERIFY(dav);
    QCOMPARE(dav->key(), QStringLiteral("dav://cloud/webdav"));
}

void TestNetwork::answersDependOnProtocol()
{
    QVERIFY(Network::answersFor(QStringLiteral("smb"), QString(), QString()).isEmpty());
    QCOMPARE(Network::answersFor(QStringLiteral("smb"), QStringLiteral("me"), QStringLiteral("pw")),
             (QStringList{QString(), QStringLiteral("pw")}));
    QCOMPARE(Network::answersFor(QStringLiteral("sftp"), QStringLiteral("me"), QStringLiteral("pw")),
             (QStringList{QStringLiteral("pw")}));
    QCOMPARE(Network::withUser(QStringLiteral("sftp://srv"), QStringLiteral("me")),
             QStringLiteral("sftp://me@srv"));
}

void TestNetwork::namesLocations()
{
    QCOMPARE(Network::defaultName(QStringLiteral("sftp://srv")), QStringLiteral("srv"));
    QVERIFY(Network::defaultName(QStringLiteral("smb://nas/media")).contains(QStringLiteral("media")));
    QVERIFY(Network::defaultName(QStringLiteral("smb://nas/media")).contains(QStringLiteral("nas")));
    QCOMPARE(Network::iconFor(QStringLiteral("sftp")), QStringLiteral("network-server"));
    QCOMPARE(Network::iconFor(QStringLiteral("smb")), QStringLiteral("folder-remote"));
}

void TestNetwork::serviceListsOnlyNetworkMounts()
{
    QTemporaryDir root;
    QVERIFY(root.isValid());
    QDir dir(root.path());
    QVERIFY(dir.mkdir(QStringLiteral("smb-share:server=nas,share=media")));
    QVERIFY(dir.mkdir(QStringLiteral("sftp:host=srv,user=me")));
    QVERIFY(dir.mkdir(QStringLiteral("mtp:host=phone")));

    NetworkService service(root.path());
    service.start();

    if (!service.available())
        QSKIP("gio no está instalado");

    const QVector<Network::MountInfo> mounts = service.mounts();
    QCOMPARE(mounts.size(), 2);
    QVERIFY(service.findMount(QStringLiteral("smb://nas/media")));
    QVERIFY(service.findMount(QStringLiteral("sftp://srv/home/me")));
    QVERIFY(!service.findMount(QStringLiteral("smb://otro/media")));

    QSignalSpy spy(&service, &NetworkService::mountsChanged);
    QVERIFY(dir.mkdir(QStringLiteral("ftp:host=files")));
    QVERIFY(spy.wait(2000));
    QCOMPARE(service.mounts().size(), 3);
}

void TestNetwork::parsesDiscoveryOutput()
{
    const QByteArray output =
        "nas\t0\t(shortcut)\tstandard::target-uri=smb://NAS.local/\n"
        "nas-ssh\t0\t(shortcut)\tstandard::target-uri=sftp://nas.local/\n"
        "nas-dup\t0\t(shortcut)\tstandard::target-uri=smb://nas.local\n"
        "raspi\t0\t(shortcut)\tstandard::target-uri=sftp://raspi.local/\n"
        "windows\t0\t(shortcut)\tstandard::target-uri=smb:///\n"
        "dnssd\t0\t(shortcut)\tstandard::target-uri=dns-sd://local/\n"
        "sin-uri\t0\t(shortcut)\n";

    const QVector<Network::DiscoveredServer> found = Network::parseDiscovery(output);
    QCOMPARE(found.size(), 3);
    QCOMPARE(found.at(0).host, QStringLiteral("nas.local"));
    QCOMPARE(found.at(0).scheme, QStringLiteral("sftp"));
    QCOMPARE(found.at(1).host, QStringLiteral("nas.local"));
    QCOMPARE(found.at(1).scheme, QStringLiteral("smb"));
    QCOMPARE(found.at(1).url, QStringLiteral("smb://nas.local"));
    QCOMPARE(found.at(2).name, QStringLiteral("raspi.local"));

    QVERIFY(Network::parseDiscovery(QByteArray()).isEmpty());
}

void TestNetwork::secretAttributesNeverContainThePassword()
{
    const QStringList withUser = Network::secretAttributes(QStringLiteral("sftp://srv"), QStringLiteral("ana"));
    QCOMPARE(withUser, (QStringList{QStringLiteral("application"), QStringLiteral("ooze-files"),
                                    QStringLiteral("key"), QStringLiteral("sftp://srv"),
                                    QStringLiteral("user"), QStringLiteral("ana")}));

    const QStringList withoutUser = Network::secretAttributes(QStringLiteral("sftp://srv"), QString());
    QCOMPARE(withoutUser.size(), 4);
}

QTEST_GUILESS_MAIN(TestNetwork)
#include "tst_network.moc"
