#include "core/Archive.h"
#include "core/FileOperations.h"

#include <QDir>
#include <QProcess>
#include <QRandomGenerator>
#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

class TestArchive : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void recognisesArchiveNames();
    void stripsArchiveSuffixes();
    void protectsNamesThatLookLikeOptions();
    void rejectsUnknownFormats();
    void formatsOnlyListInstalledTools();

    void zipRoundTrip();
    void tarGzipRoundTrip();
    void tarXzRoundTrip();
    void singleFolderKeepsItsOwnName();
    void renamedArchiveKeepsTheFolderName();
    void extractionNeverReplacesExistingFolders();
    void severalEntriesUseTheArchiveName();
    void leavesNoStagingFolderBehind();
    void multipleItemsUseTheFolderName();
    void namesAreMadeUnique();
    void corruptArchiveLeavesNothingBehind();
    void compressionCanBeUndone();
    void compressionReportsPercent();
    void passwordProtectsArchives();
    void extractingProtectedArchivesAsksForThePassword_data();
    void extractingProtectedArchivesAsksForThePassword();
    void splitArchivesCreateVolumesAndExtract_data();
    void splitArchivesCreateVolumesAndExtract();

private:
    QTemporaryDir m_dataDir;

    static QString write(const QString &path, const QByteArray &content);
    static QByteArray read(const QString &path);
    static bool has(const char *tool);
    bool run(FileOperations &ops, const std::function<void()> &start, QString *created = nullptr,
             QString *message = nullptr);
};

void TestArchive::initTestCase()
{
    QVERIFY(m_dataDir.isValid());
    qputenv("XDG_DATA_HOME", m_dataDir.path().toUtf8());
}

QString TestArchive::write(const QString &path, const QByteArray &content)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write(content);
    return path;
}

QByteArray TestArchive::read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

bool TestArchive::has(const char *tool)
{
    return !QStandardPaths::findExecutable(QLatin1String(tool)).isEmpty();
}

bool TestArchive::run(FileOperations &ops, const std::function<void()> &start, QString *created,
                      QString *message)
{
    QSignalSpy finished(&ops, &FileOperations::operationFinished);
    start();
    if (!QTest::qWaitFor([&] { return finished.count() > 0; }, 20000))
        return false;

    const QList<QVariant> args = finished.last();
    if (message)
        *message = args.at(2).toString();
    if (created)
        *created = args.at(3).toString();
    return args.at(1).toBool();
}

void TestArchive::recognisesArchiveNames()
{
    for (const char *name : {"a.zip", "A.ZIP", "b.tar", "c.tar.gz", "c.TGZ", "d.tar.xz", "e.tar.zst",
                             "f.tar.bz2", "g.7z", "h.rar", "x.txz"})
        QVERIFY2(Archive::isArchiveName(QLatin1String(name)), name);

    for (const char *name : {"a.txt", "zip", "a.gz", "b.xz", "c.tar.gz.bak", "d.zipx", ""})
        QVERIFY2(!Archive::isArchiveName(QLatin1String(name)), name);
}

void TestArchive::stripsArchiveSuffixes()
{
    QCOMPARE(Archive::baseNameWithoutSuffix(QStringLiteral("proyecto.tar.gz")),
             QStringLiteral("proyecto"));
    QCOMPARE(Archive::baseNameWithoutSuffix(QStringLiteral("proyecto.zip")),
             QStringLiteral("proyecto"));
    QCOMPARE(Archive::baseNameWithoutSuffix(QStringLiteral("a.b.tar.xz")), QStringLiteral("a.b"));
    QCOMPARE(Archive::baseNameWithoutSuffix(QStringLiteral("nota.txt")), QStringLiteral("nota.txt"));
    QCOMPARE(Archive::baseNameWithoutSuffix(QStringLiteral(".zip")), QStringLiteral(".zip"));
    QCOMPARE(Archive::suffixForFormat(QStringLiteral("tar.xz")), QStringLiteral(".tar.xz"));
    QVERIFY(Archive::suffixForFormat(QStringLiteral("rar")).isEmpty());
}

void TestArchive::protectsNamesThatLookLikeOptions()
{
    if (!has("tar"))
        QSKIP("tar no está instalado");

    QString error;
    const Archive::Command command = Archive::compressCommand(
        QStringLiteral("tar.gz"), QStringLiteral("/tmp/out.tar.gz"),
        {QStringLiteral("-rf"), QStringLiteral("normal")}, QStringLiteral("/tmp"), &error);

    QVERIFY(command.isValid());
    QVERIFY(command.arguments.contains(QStringLiteral("./-rf")));
    QVERIFY(command.arguments.contains(QStringLiteral("normal")));
    QVERIFY(!command.arguments.contains(QStringLiteral("-rf")));
}

void TestArchive::rejectsUnknownFormats()
{
    QString error;
    QVERIFY(!Archive::compressCommand(QStringLiteral("rar"), QStringLiteral("/tmp/a.rar"),
                                      {QStringLiteral("x")}, QStringLiteral("/tmp"), &error)
                 .isValid());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(!Archive::compressCommand(QStringLiteral("zip"), QStringLiteral("/tmp/a.zip"), {},
                                      QStringLiteral("/tmp"), &error)
                 .isValid());
    QVERIFY(!error.isEmpty());

    error.clear();
    QVERIFY(!Archive::extractCommand(QStringLiteral("/tmp/nota.txt"), QStringLiteral("/tmp/x"), &error)
                 .isValid());
    QVERIFY(!error.isEmpty());
}

void TestArchive::formatsOnlyListInstalledTools()
{
    const QVariantList formats = Archive::availableFormats();
    QStringList ids;
    for (const QVariant &format : formats)
        ids.append(format.toMap().value(QStringLiteral("id")).toString());

    QCOMPARE(ids.contains(QStringLiteral("zip")), has("zip") || has("7z") || has("7zz")
                                                      || has("7za") || has("bsdtar"));
    QCOMPARE(ids.contains(QStringLiteral("tar.gz")), has("tar") && has("gzip"));
    QCOMPARE(ids.contains(QStringLiteral("tar.zst")), has("tar") && has("zstd"));
}

void TestArchive::zipRoundTrip()
{
    if (!has("zip") || !has("unzip"))
        QSKIP("zip/unzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("informe.txt")), "hola zip");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("informe.txt")))},
                     QStringLiteral("zip"));
    }, &created));
    QCOMPARE(created, QStringLiteral("informe.zip"));
    QVERIFY(QFileInfo::exists(dir.filePath(QStringLiteral("informe.zip"))));

    QVERIFY(QFile::remove(dir.filePath(QStringLiteral("informe.txt"))));
    QVERIFY(run(ops, [&] {
        ops.extract(QUrl::fromLocalFile(dir.filePath(QStringLiteral("informe.zip"))));
    }, &created));
    QCOMPARE(created, QStringLiteral("informe"));
    QCOMPARE(read(dir.filePath(QStringLiteral("informe/informe.txt"))), QByteArray("hola zip"));
}

void TestArchive::tarGzipRoundTrip()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("Mi carpeta/uno.txt")), "uno");
    write(dir.filePath(QStringLiteral("Mi carpeta/sub/dos.txt")), "dos");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("Mi carpeta")))},
                     QStringLiteral("tar.gz"));
    }, &created));
    QCOMPARE(created, QStringLiteral("Mi carpeta.tar.gz"));

    QVERIFY(QDir(dir.filePath(QStringLiteral("Mi carpeta"))).removeRecursively());
    QVERIFY(run(ops, [&] {
        ops.extract(QUrl::fromLocalFile(dir.filePath(QStringLiteral("Mi carpeta.tar.gz"))));
    }, &created));
    QCOMPARE(created, QStringLiteral("Mi carpeta"));
    QCOMPARE(read(dir.filePath(QStringLiteral("Mi carpeta/uno.txt"))), QByteArray("uno"));
    QCOMPARE(read(dir.filePath(QStringLiteral("Mi carpeta/sub/dos.txt"))), QByteArray("dos"));
}

void TestArchive::tarXzRoundTrip()
{
    if (!has("tar") || !has("xz"))
        QSKIP("tar/xz no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("-raro.txt")), "guion");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("-raro.txt")))},
                     QStringLiteral("tar.xz"));
    }, &created));
    QVERIFY(QFileInfo::exists(dir.filePath(created)));

    QVERIFY(QFile::remove(dir.filePath(QStringLiteral("-raro.txt"))));
    QString extracted;
    QVERIFY(run(ops, [&] { ops.extract(QUrl::fromLocalFile(dir.filePath(created))); }, &extracted));
    QCOMPARE(read(dir.filePath(extracted + QStringLiteral("/-raro.txt"))), QByteArray("guion"));
}

void TestArchive::singleFolderKeepsItsOwnName()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("Proyecto/leeme.txt")), "hola");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("Proyecto")))},
                     QStringLiteral("tar.gz"));
    }, &created));

    QVERIFY(QDir(dir.filePath(QStringLiteral("Proyecto"))).removeRecursively());
    QVERIFY(run(ops, [&] { ops.extract(QUrl::fromLocalFile(dir.filePath(created))); }, &created));
    QCOMPARE(created, QStringLiteral("Proyecto"));
    QCOMPARE(read(dir.filePath(QStringLiteral("Proyecto/leeme.txt"))), QByteArray("hola"));
    QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("Proyecto/Proyecto"))));
}

void TestArchive::renamedArchiveKeepsTheFolderName()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("Original/dato.txt")), "dato");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("Original")))},
                     QStringLiteral("tar.gz"));
    }, &created));

    QVERIFY(QFile::rename(dir.filePath(created), dir.filePath(QStringLiteral("copia-renombrada.tar.gz"))));
    QVERIFY(QDir(dir.filePath(QStringLiteral("Original"))).removeRecursively());

    QVERIFY(run(ops, [&] {
        ops.extract(QUrl::fromLocalFile(dir.filePath(QStringLiteral("copia-renombrada.tar.gz"))));
    }, &created));
    QCOMPARE(created, QStringLiteral("Original"));
    QCOMPARE(read(dir.filePath(QStringLiteral("Original/dato.txt"))), QByteArray("dato"));
    QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("copia-renombrada"))));
}

void TestArchive::extractionNeverReplacesExistingFolders()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("Datos/nuevo.txt")), "nuevo");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("Datos")))},
                     QStringLiteral("tar.gz"));
    }, &created));

    write(dir.filePath(QStringLiteral("Datos/previo.txt")), "previo");

    QString extracted;
    QVERIFY(run(ops, [&] { ops.extract(QUrl::fromLocalFile(dir.filePath(created))); }, &extracted));
    QCOMPARE(extracted, QStringLiteral("Datos (2)"));
    QCOMPARE(read(dir.filePath(QStringLiteral("Datos/previo.txt"))), QByteArray("previo"));
    QCOMPARE(read(dir.filePath(QStringLiteral("Datos (2)/nuevo.txt"))), QByteArray("nuevo"));
}

void TestArchive::severalEntriesUseTheArchiveName()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("Origen/a.txt")), "a");
    write(dir.filePath(QStringLiteral("Origen/b.txt")), "b");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("Origen/a.txt"))),
                      QUrl::fromLocalFile(dir.filePath(QStringLiteral("Origen/b.txt")))},
                     QStringLiteral("tar.gz"));
    }, &created));
    QCOMPARE(created, QStringLiteral("Origen.tar.gz"));

    QVERIFY(QDir(dir.filePath(QStringLiteral("Origen"))).removeRecursively());

    QVERIFY(QFile::rename(dir.filePath(created), dir.filePath(QStringLiteral("lote.tar.gz"))));
    QString extracted;
    QVERIFY(run(ops, [&] {
        ops.extract(QUrl::fromLocalFile(dir.filePath(QStringLiteral("lote.tar.gz"))));
    }, &extracted));
    QCOMPARE(extracted, QStringLiteral("lote"));
    QCOMPARE(read(dir.filePath(QStringLiteral("lote/a.txt"))), QByteArray("a"));
    QCOMPARE(read(dir.filePath(QStringLiteral("lote/b.txt"))), QByteArray("b"));
}

void TestArchive::leavesNoStagingFolderBehind()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("Limpio/x.txt")), "x");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("Limpio")))},
                     QStringLiteral("tar.gz"));
    }, &created));
    QVERIFY(QDir(dir.filePath(QStringLiteral("Limpio"))).removeRecursively());
    QVERIFY(run(ops, [&] { ops.extract(QUrl::fromLocalFile(dir.filePath(created))); }, &created));

    const QStringList entries = QDir(dir.path()).entryList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden);
    for (const QString &entry : entries)
        QVERIFY2(!entry.startsWith(QStringLiteral(".ooze-tmp-")), qPrintable(entry));
}

void TestArchive::multipleItemsUseTheFolderName()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString folder = dir.filePath(QStringLiteral("Fotos"));
    write(folder + QStringLiteral("/a.txt"), "a");
    write(folder + QStringLiteral("/b.txt"), "b");

    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(folder + QStringLiteral("/a.txt")),
                      QUrl::fromLocalFile(folder + QStringLiteral("/b.txt"))},
                     QStringLiteral("tar.gz"));
    }, &created));
    QCOMPARE(created, QStringLiteral("Fotos.tar.gz"));
}

void TestArchive::namesAreMadeUnique()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("datos.txt")), "x");

    FileOperations ops;
    QString first;
    QString second;
    const QUrl source = QUrl::fromLocalFile(dir.filePath(QStringLiteral("datos.txt")));
    QVERIFY(run(ops, [&] { ops.compress({source}, QStringLiteral("tar.gz")); }, &first));
    QVERIFY(run(ops, [&] { ops.compress({source}, QStringLiteral("tar.gz")); }, &second));

    QCOMPARE(first, QStringLiteral("datos.tar.gz"));
    QCOMPARE(second, QStringLiteral("datos (2).tar.gz"));
}

void TestArchive::corruptArchiveLeavesNothingBehind()
{
    if (!has("unzip"))
        QSKIP("unzip no está instalado");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("roto.zip")), QByteArray("esto no es un zip"));

    FileOperations ops;
    QString message;
    QVERIFY(!run(ops, [&] {
        ops.extract(QUrl::fromLocalFile(dir.filePath(QStringLiteral("roto.zip"))));
    }, nullptr, &message));
    QVERIFY(!message.isEmpty());
    QVERIFY(!QFileInfo::exists(dir.filePath(QStringLiteral("roto"))));
}

void TestArchive::compressionCanBeUndone()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    write(dir.filePath(QStringLiteral("a.txt")), "a");

    FileOperations ops;
    QSignalSpy recorded(&ops, &FileOperations::changeRecorded);
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("a.txt")))},
                     QStringLiteral("tar.gz"));
    }, &created));
    QTRY_COMPARE(recorded.count(), 1);

    JournalEntry entry;
    entry.kind = static_cast<JournalEntry::Kind>(recorded.last().at(0).toInt());
    entry.label = recorded.last().at(1).toString();
    entry.firsts = recorded.last().at(2).toStringList();
    entry.seconds = recorded.last().at(3).toStringList();
    QCOMPARE(entry.label, QStringLiteral("Comprimir"));

    QSignalSpy applied(&ops, &FileOperations::journalApplied);
    ops.applyJournal(entry, true);
    QTRY_COMPARE(applied.count(), 1);
    QVERIFY(applied.last().at(1).toBool());
    QVERIFY(!QFileInfo::exists(dir.filePath(created)));
}

void TestArchive::extractingProtectedArchivesAsksForThePassword_data()
{
    QTest::addColumn<QString>("format");
    QTest::newRow("zip") << QStringLiteral("zip");
    QTest::newRow("7z") << QStringLiteral("7z");
}

void TestArchive::extractingProtectedArchivesAsksForThePassword()
{
    QFETCH(QString, format);
    if (!Archive::supportsPassword(format))
        QSKIP("7-Zip no está instalado");

    QTemporaryDir dir;
    const QString source = write(dir.filePath(QStringLiteral("secreto.txt")), "contenido");
    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(source)}, format, QStringLiteral("cofre"), QStringLiteral("clave 123"));
    }, &created));
    QVERIFY(QFile::remove(source));

    const QUrl archive = QUrl::fromLocalFile(dir.filePath(created));
    QSignalSpy asked(&ops, &FileOperations::extractPassphraseRequested);

    QVERIFY(!run(ops, [&] { ops.extract(archive); }));
    QCOMPARE(asked.count(), 1);
    QCOMPARE(asked.last().at(1).toBool(), false);

    QVERIFY(!run(ops, [&] { ops.extract(archive, QStringLiteral("mala")); }));
    QCOMPARE(asked.count(), 2);
    QCOMPARE(asked.last().at(1).toBool(), true);
    QCOMPARE(QDir(dir.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot).size(), 1);

    QVERIFY(run(ops, [&] { ops.extract(archive, QStringLiteral("clave 123")); }, &created));
    QCOMPARE(read(dir.filePath(created + QStringLiteral("/secreto.txt"))), QByteArray("contenido"));
}

void TestArchive::splitArchivesCreateVolumesAndExtract_data()
{
    QTest::addColumn<QString>("format");
    QTest::addColumn<QString>("password");
    QTest::newRow("zip") << QStringLiteral("zip") << QString();
    QTest::newRow("7z") << QStringLiteral("7z") << QString();
    QTest::newRow("7z con clave") << QStringLiteral("7z") << QStringLiteral("clave");
}

void TestArchive::splitArchivesCreateVolumesAndExtract()
{
    QFETCH(QString, format);
    QFETCH(QString, password);
    if (!Archive::supportsVolumes(format))
        QSKIP("7-Zip no está instalado");

    QByteArray content(3 * 1024 * 1024, Qt::Uninitialized);
    for (char &byte : content)
        byte = char(QRandomGenerator::global()->generate());

    QTemporaryDir dir;
    const QString source = write(dir.filePath(QStringLiteral("grande.bin")), content);
    FileOperations ops;
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(source)}, format, QStringLiteral("partes"), password, 1);
    }, &created));
    QCOMPARE(created, QStringLiteral("partes.%1.001").arg(format));
    QVERIFY(QFile::exists(dir.filePath(QStringLiteral("partes.%1.003").arg(format))));
    QCOMPARE(FileOperations::archiveTargetName({QUrl::fromLocalFile(source)}, QStringLiteral("partes"),
                                               format, nullptr, true),
             QStringLiteral("partes (2).%1.001").arg(format));
    QVERIFY(QFile::remove(source));

    QVERIFY(Archive::isArchiveName(created));
    QVERIFY(run(ops, [&] { ops.extract(QUrl::fromLocalFile(dir.filePath(created)), password); }, &created));
    const QString extracted = QFileInfo(dir.filePath(created)).isDir()
        ? dir.filePath(created + QStringLiteral("/grande.bin"))
        : dir.filePath(created);
    QCOMPARE(read(extracted), content);
}

QTEST_GUILESS_MAIN(TestArchive)

void TestArchive::compressionReportsPercent()
{
    if (!has("tar") || !has("gzip"))
        QSKIP("tar/gzip no están instalados");

    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    QByteArray payload(96 * 1024 * 1024, '\0');
    QRandomGenerator generator(7);
    for (qsizetype i = 0; i < payload.size(); i += 4)
        *reinterpret_cast<quint32 *>(payload.data() + i) = generator.generate();
    write(dir.filePath(QStringLiteral("datos/grande.bin")), payload);

    FileOperations ops;
    QSignalSpy percentSpy(&ops, &FileOperations::operationPercent);
    QSignalSpy bytesSpy(&ops, &FileOperations::operationBytes);
    QString created;
    QVERIFY(run(ops, [&] {
        ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("datos")))},
                     QStringLiteral("tar.gz"));
    }, &created));

    QVERIFY(!percentSpy.isEmpty());
    int previous = -1;
    for (const QList<QVariant> &emission : std::as_const(percentSpy)) {
        const int value = emission.at(0).toInt();
        QVERIFY(value >= 0 && value <= 99);
        QVERIFY(value >= previous);
        previous = value;
    }
    QVERIFY(!bytesSpy.isEmpty());
    QCOMPARE(bytesSpy.last().at(1).toLongLong(), qint64(payload.size()));
}

void TestArchive::passwordProtectsArchives()
{
    QString seven;
    for (const char *name : {"7zz", "7z", "7za", "7zr"}) {
        seven = QStandardPaths::findExecutable(QLatin1String(name));
        if (!seven.isEmpty())
            break;
    }
    if (seven.isEmpty())
        QSKIP("7-Zip no está instalado");

    QVERIFY(Archive::supportsPassword(QStringLiteral("zip")));
    QVERIFY(Archive::supportsPassword(QStringLiteral("7z")));
    QVERIFY(!Archive::supportsPassword(QStringLiteral("tar.gz")));

    QString error;
    const Archive::Command rejected = Archive::compressCommand(
        QStringLiteral("tar.gz"), QStringLiteral("/tmp/x.tar.gz"), {QStringLiteral("a")},
        QStringLiteral("/tmp"), &error, QStringLiteral("clave"));
    QVERIFY(!rejected.isValid());

    const Archive::Command command = Archive::compressCommand(
        QStringLiteral("7z"), QStringLiteral("/tmp/x.7z"), {QStringLiteral("a")},
        QStringLiteral("/tmp"), &error, QStringLiteral("clave"));
    QVERIFY(command.isValid());
    QVERIFY(!command.arguments.join(QLatin1Char(' ')).contains(QLatin1String("clave")));
    QVERIFY(command.input.contains("clave"));

    for (const QString &format : {QStringLiteral("7z"), QStringLiteral("zip")}) {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        write(dir.filePath(QStringLiteral("datos/nota.txt")), "secreto");

        FileOperations ops;
        QString created;
        QVERIFY(run(ops, [&] {
            ops.compress({QUrl::fromLocalFile(dir.filePath(QStringLiteral("datos")))}, format,
                         QString(), QStringLiteral("clave segura"));
        }, &created));

        const QString archive = dir.filePath(created);
        QVERIFY(QFileInfo::exists(archive));

        QProcess good;
        good.start(seven, QStringList{QStringLiteral("t"), QStringLiteral("-pclave segura"), archive});
        QVERIFY(good.waitForFinished(10000));
        QCOMPARE(good.exitCode(), 0);

        QProcess bad;
        bad.start(seven, QStringList{QStringLiteral("t"), QStringLiteral("-pincorrecta"), archive});
        QVERIFY(bad.waitForFinished(10000));
        QVERIFY(bad.exitCode() != 0);
    }
}

#include "tst_archive.moc"
