#include "core/ArchiveIndex.h"
#include "core/CancelToken.h"
#include "core/PathUtils.h"
#include "vfs/ArchiveVfs.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

class TestArchiveVfs : public QObject
{
    Q_OBJECT

private slots:
    void normalizesInnerPaths();
    void buildsImplicitDirectories();
    void urlRoundTrip();
    void parentLeavesTheArchive();
    void breadcrumbIncludesArchive();
    void listsZipByLevels();
    void rejectsMissingFolders();
};

void TestArchiveVfs::normalizesInnerPaths()
{
    std::string out;
    QVERIFY(ArchiveIndex::normalize("./a//b/./c/", &out));
    QCOMPARE(QString::fromStdString(out), QStringLiteral("a/b/c"));
    QVERIFY(!ArchiveIndex::normalize("a/../b", &out));
    QVERIFY(!ArchiveIndex::normalize("./", &out));
}

void TestArchiveVfs::buildsImplicitDirectories()
{
    ArchiveIndex::Index index;
    ArchiveIndex::Raw raw;
    raw.path = "a/b/c.txt";
    raw.size = 5;
    index.add(raw);

    QVERIFY(index.isDirectory("a"));
    QVERIFY(index.isDirectory("a/b"));
    QVERIFY(index.find("a")->implicit);
    QCOMPARE(index.children("a/b")->size(), size_t(1));
}

void TestArchiveVfs::urlRoundTrip()
{
    const QByteArray archive = "/tmp/dir with space/a!b.zip";
    const QByteArray inner = "x y/ñ&=?.txt";
    const QUrl url = PathUtils::archiveUrl(archive, inner);
    QVERIFY(PathUtils::isArchive(url));

    QByteArray gotArchive;
    QByteArray gotInner;
    QVERIFY(PathUtils::parseArchiveUrl(url, &gotArchive, &gotInner));
    QCOMPARE(gotArchive, archive);
    QCOMPARE(gotInner, inner);
    QCOMPARE(PathUtils::normalized(url), url);
}

void TestArchiveVfs::parentLeavesTheArchive()
{
    const QUrl deep = PathUtils::archiveUrl("/tmp/a.zip", "x/y");
    QCOMPARE(PathUtils::parent(deep), PathUtils::archiveUrl("/tmp/a.zip", "x"));
    QCOMPARE(PathUtils::parent(PathUtils::archiveUrl("/tmp/a.zip", "x")), PathUtils::archiveUrl("/tmp/a.zip"));
    QCOMPARE(PathUtils::parent(PathUtils::archiveUrl("/tmp/a.zip")), PathUtils::fromLocalBytes("/tmp"));
}

void TestArchiveVfs::breadcrumbIncludesArchive()
{
    const QVariantList crumbs = PathUtils::breadcrumb(PathUtils::archiveUrl("/tmp/a.zip", "x/y"));
    QVERIFY(crumbs.size() >= 4);
    QCOMPARE(crumbs.last().toMap().value(QStringLiteral("name")).toString(), QStringLiteral("y"));
    QVERIFY(crumbs.at(crumbs.size() - 3).toMap().value(QStringLiteral("archive")).toBool());
}

void TestArchiveVfs::listsZipByLevels()
{
    if (QStandardPaths::findExecutable(QStringLiteral("zip")).isEmpty())
        QSKIP("zip no está instalado");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QVERIFY(QDir(dir.path()).mkpath(QStringLiteral("src/sub")));
    QFile file(dir.filePath(QStringLiteral("src/sub/a.txt")));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("hola");
    file.close();

    QProcess zip;
    zip.setWorkingDirectory(dir.path());
    zip.start(QStringLiteral("zip"), {QStringLiteral("-r"), QStringLiteral("-q"), QStringLiteral("t.zip"), QStringLiteral("src")});
    QVERIFY(zip.waitForFinished());

    const QByteArray archive = QFile::encodeName(dir.filePath(QStringLiteral("t.zip")));
    ArchiveVfs vfs;
    CancelToken token;

    const auto list = [&](const QByteArray &inner, VfsError *error) {
        QVector<VfsEntry> all;
        vfs.list(PathUtils::archiveUrl(archive, inner),
                 [&](QVector<VfsEntry> &&batch, const VfsError &e) {
                     if (batch.isEmpty())
                         *error = e;
                     else
                         all += batch;
                 },
                 token);
        return all;
    };

    VfsError error;
    QVector<VfsEntry> root = list({}, &error);
    QVERIFY(!error.isValid());
    QCOMPARE(root.size(), 1);
    QCOMPARE(root.first().displayName, QStringLiteral("src"));
    QCOMPARE(root.first().kind, EntryKind::Directory);

    QVector<VfsEntry> sub = list("src/sub", &error);
    QCOMPARE(sub.size(), 1);
    QCOMPARE(sub.first().displayName, QStringLiteral("a.txt"));
    QCOMPARE(sub.first().size, qint64(4));
}

void TestArchiveVfs::rejectsMissingFolders()
{
    ArchiveVfs vfs;
    CancelToken token;
    VfsError error;
    vfs.list(PathUtils::archiveUrl("/nonexistent/none.zip"),
             [&](QVector<VfsEntry> &&, const VfsError &e) { error = e; }, token);
    QVERIFY(error.isValid());
}

QTEST_GUILESS_MAIN(TestArchiveVfs)
#include "tst_archivevfs.moc"
