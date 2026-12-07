#include "core/FilePermissions.h"
#include "core/FolderSize.h"
#include "core/SelectionSummary.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <unistd.h>

namespace {

SelectionSummary::Item item(bool isDirectory, qint64 size, const QString &mime, const QDateTime &modified = {})
{
    SelectionSummary::Item value;
    value.isDirectory = isDirectory;
    value.size = size;
    value.mime = mime;
    value.modified = modified;
    return value;
}

}

class TestProperties : public QObject
{
    Q_OBJECT

private slots:
    void init();

    void symbolicAndOctalText();
    void setModeKeepsOtherBits();
    void setExecutableAddsOnlyOwnerBit();
    void clearingExecutableRemovesEveryClass();
    void ownerCanChangeMode();
    void missingPathsFail();

    void categoriesFollowMimeTypes();
    void summaryCountsFilesAndFolders();
    void summaryTracksDates();
    void summaryFlagsUnknownSizes();

    void folderSizeCountsNestedFiles();
    void folderSizeCountsHardLinksOnce();
    void folderSizeStopsWhenCancelled();
    void serviceReportsTotals();
    void serviceDropsCancelledRuns();

private:
    QTemporaryDir m_root;

    QString write(const QString &relative, int size) const;
    QString makeTree() const;
};

void TestProperties::init()
{
    QVERIFY(m_root.isValid());
    QDir(m_root.path()).removeRecursively();
    QDir().mkpath(m_root.path());
}

QString TestProperties::write(const QString &relative, int size) const
{
    const QString path = m_root.filePath(relative);
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write(QByteArray(size, 'x'));
    return path;
}

QString TestProperties::makeTree() const
{
    write(QStringLiteral("tree/a.txt"), 100);
    write(QStringLiteral("tree/sub/b.txt"), 50);
    write(QStringLiteral("tree/sub/deeper/c.txt"), 25);
    return m_root.filePath(QStringLiteral("tree"));
}

void TestProperties::symbolicAndOctalText()
{
    QCOMPARE(FilePermissions::symbolic(0744), QStringLiteral("rwxr--r--"));
    QCOMPARE(FilePermissions::symbolic(0), QStringLiteral("---------"));
    QCOMPARE(FilePermissions::octal(0744), QStringLiteral("744"));
    QCOMPARE(FilePermissions::octal(0006), QStringLiteral("006"));
}

void TestProperties::setModeKeepsOtherBits()
{
    const QString path = write(QStringLiteral("file.txt"), 4);
    QString error;

    QVERIFY(FilePermissions::setMode(path, 0640, &error));
    QCOMPARE(FilePermissions::modeOf(path), 0640);

    QVERIFY(FilePermissions::setMode(path, FilePermissions::modeOf(path) ^ FilePermissions::kOtherRead, &error));
    QCOMPARE(FilePermissions::modeOf(path), 0644);
}

void TestProperties::setExecutableAddsOnlyOwnerBit()
{
    const QString path = write(QStringLiteral("run.sh"), 4);
    QString error;
    QVERIFY(FilePermissions::setMode(path, 0644, &error));

    QVERIFY(FilePermissions::setExecutable(path, true, &error));
    QCOMPARE(FilePermissions::modeOf(path), 0744);
}

void TestProperties::clearingExecutableRemovesEveryClass()
{
    const QString path = write(QStringLiteral("run.sh"), 4);
    QString error;
    QVERIFY(FilePermissions::setMode(path, 0755, &error));

    QVERIFY(FilePermissions::setExecutable(path, false, &error));
    QCOMPARE(FilePermissions::modeOf(path), 0644);
}

void TestProperties::ownerCanChangeMode()
{
    const QString path = write(QStringLiteral("mine.txt"), 4);
    QVERIFY(FilePermissions::canChange(path));
}

void TestProperties::missingPathsFail()
{
    const QString path = m_root.filePath(QStringLiteral("missing"));
    QString error;

    QCOMPARE(FilePermissions::modeOf(path), -1);
    QVERIFY(!FilePermissions::canChange(path));
    QVERIFY(!FilePermissions::setMode(path, 0644, &error));
    QVERIFY(!error.isEmpty());
    error.clear();
    QVERIFY(!FilePermissions::setExecutable(path, true, &error));
    QVERIFY(!error.isEmpty());
}

void TestProperties::categoriesFollowMimeTypes()
{
    using SelectionSummary::Category;
    using SelectionSummary::categoryOf;

    QCOMPARE(categoryOf(QStringLiteral("image/png")), Category::Images);
    QCOMPARE(categoryOf(QStringLiteral("audio/flac")), Category::Audio);
    QCOMPARE(categoryOf(QStringLiteral("video/mp4")), Category::Video);
    QCOMPARE(categoryOf(QStringLiteral("application/pdf")), Category::Documents);
    QCOMPARE(categoryOf(QStringLiteral("text/plain")), Category::Documents);
    QCOMPARE(categoryOf(QStringLiteral("application/vnd.oasis.opendocument.text")), Category::Documents);
    QCOMPARE(categoryOf(QStringLiteral("application/zip")), Category::Archives);
    QCOMPARE(categoryOf(QStringLiteral("application/x-compressed-tar")), Category::Archives);
    QCOMPARE(categoryOf(QStringLiteral("application/x-shellscript")), Category::Other);
    QCOMPARE(categoryOf(QString()), Category::Other);
}

void TestProperties::summaryCountsFilesAndFolders()
{
    QVector<SelectionSummary::Item> items;
    items.append(item(false, 100, QStringLiteral("image/png")));
    items.append(item(false, 200, QStringLiteral("image/jpeg")));
    items.append(item(false, 50, QStringLiteral("application/pdf")));
    items.append(item(true, 4096, QString()));

    const SelectionSummary::Totals totals = SelectionSummary::summarize(items);

    QCOMPARE(totals.files, 3);
    QCOMPARE(totals.folders, 1);
    QCOMPARE(totals.bytes, qint64(350));
    QVERIFY(!totals.incomplete);
    QCOMPARE(totals.categories[size_t(SelectionSummary::Category::Images)], 2);
    QCOMPARE(totals.categories[size_t(SelectionSummary::Category::Documents)], 1);
    QCOMPARE(totals.categories[size_t(SelectionSummary::Category::Other)], 0);
}

void TestProperties::summaryTracksDates()
{
    const QDateTime early(QDate(2026, 11, 14), QTime(9, 0));
    const QDateTime late(QDate(2026, 12, 6), QTime(21, 12));

    QVector<SelectionSummary::Item> items;
    items.append(item(false, 1, QStringLiteral("text/plain"), late));
    items.append(item(true, -1, QString(), early));
    items.append(item(false, 1, QStringLiteral("text/plain"), QDateTime()));

    const SelectionSummary::Totals totals = SelectionSummary::summarize(items);

    QCOMPARE(totals.newest, late);
    QCOMPARE(totals.oldest, early);
}

void TestProperties::summaryFlagsUnknownSizes()
{
    QVector<SelectionSummary::Item> items;
    items.append(item(false, 10, QStringLiteral("text/plain")));
    items.append(item(false, -1, QStringLiteral("text/plain")));

    const SelectionSummary::Totals totals = SelectionSummary::summarize(items);

    QVERIFY(totals.incomplete);
    QCOMPARE(totals.bytes, qint64(10));
}

void TestProperties::folderSizeCountsNestedFiles()
{
    const QString tree = makeTree();
    CancelToken token;

    const FolderSize::Totals totals = FolderSize::compute(tree, token);

    QCOMPARE(totals.bytes, qint64(175));
    QCOMPARE(totals.files, 3);
    QCOMPARE(totals.folders, 2);
    QVERIFY(totals.onDisk >= 0);
}

void TestProperties::folderSizeCountsHardLinksOnce()
{
    const QString original = write(QStringLiteral("tree/original.bin"), 80);
    QCOMPARE(::link(QFile::encodeName(original).constData(),
                    QFile::encodeName(m_root.filePath(QStringLiteral("tree/alias.bin"))).constData()), 0);
    CancelToken token;

    const FolderSize::Totals totals = FolderSize::compute(m_root.filePath(QStringLiteral("tree")), token);

    QCOMPARE(totals.bytes, qint64(80));
    QCOMPARE(totals.files, 1);
}

void TestProperties::folderSizeStopsWhenCancelled()
{
    const QString tree = makeTree();
    CancelToken token;
    token.cancel();

    const FolderSize::Totals totals = FolderSize::compute(tree, token);

    QCOMPARE(totals.files, 0);
    QCOMPARE(totals.bytes, qint64(0));
}

void TestProperties::serviceReportsTotals()
{
    const QString tree = makeTree();
    FolderSizeService service;
    QSignalSpy finished(&service, &FolderSizeService::finished);

    service.start(tree);
    QVERIFY(service.isRunning());
    QVERIFY(finished.wait(5000));

    QCOMPARE(finished.count(), 1);
    QCOMPARE(finished.at(0).at(0).toLongLong(), qint64(175));
    QCOMPARE(finished.at(0).at(2).toInt(), 3);
    QVERIFY(!service.isRunning());
}

void TestProperties::serviceDropsCancelledRuns()
{
    const QString tree = makeTree();
    FolderSizeService service;
    QSignalSpy finished(&service, &FolderSizeService::finished);

    service.start(tree);
    service.cancel();
    QTest::qWait(200);

    QCOMPARE(finished.count(), 0);
    QVERIFY(!service.isRunning());
}

QTEST_GUILESS_MAIN(TestProperties)

#include "tst_properties.moc"
