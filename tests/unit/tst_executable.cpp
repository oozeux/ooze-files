#include "core/Executable.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>

class TestExecutable : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    void scriptWithShebangIsAScript();
    void plainTextIsNotExecutable();
    void elfWithProgramSuffixIsBinaryEvenWithoutPermission();
    void elfWithExecutePermissionIsBinary();
    void elfWithoutPermissionOrSuffixIsIgnored();
    void sharedLibrariesAreIgnored();
    void fakeProgramSuffixIsIgnored();
    void directoriesAreIgnored();
    void makeRunnableAddsOwnerPermission();
    void runRefusesFilesWithoutPermission();
    void runStartsTheProgramInItsFolder();

private:
    QTemporaryDir m_root;

    QString write(const QString &name, const QByteArray &content, bool executable = false) const;
    static QByteArray elfHeader();
};

QByteArray TestExecutable::elfHeader()
{
    QByteArray data;
    data.append(char(0x7f));
    data.append("ELF");
    data.append(QByteArray(60, '\0'));
    return data;
}

QString TestExecutable::write(const QString &name, const QByteArray &content, bool executable) const
{
    const QString path = m_root.filePath(name);
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return {};
    file.write(content);
    file.close();

    QFile::Permissions permissions = QFile::ReadOwner | QFile::WriteOwner;
    if (executable)
        permissions |= QFile::ExeOwner;
    QFile::setPermissions(path, permissions);
    return path;
}

void TestExecutable::initTestCase()
{
    QVERIFY(m_root.isValid());
}

void TestExecutable::scriptWithShebangIsAScript()
{
    const QString path = write(QStringLiteral("hello.sh"), "#!/bin/sh\necho hi\n");
    QCOMPARE(Executable::kindOf(path), Executable::Kind::Script);
    QVERIFY(!Executable::isRunnable(path));
}

void TestExecutable::plainTextIsNotExecutable()
{
    const QString path = write(QStringLiteral("notes.txt"), "hola\n", true);
    QCOMPARE(Executable::kindOf(path), Executable::Kind::None);
}

void TestExecutable::elfWithProgramSuffixIsBinaryEvenWithoutPermission()
{
    const QString path = write(QStringLiteral("game.x86_64"), elfHeader());
    QCOMPARE(Executable::kindOf(path), Executable::Kind::Binary);
    QVERIFY(!Executable::isRunnable(path));

    const QString image = write(QStringLiteral("App.AppImage"), elfHeader());
    QCOMPARE(Executable::kindOf(image), Executable::Kind::Binary);
}

void TestExecutable::elfWithExecutePermissionIsBinary()
{
    const QString path = write(QStringLiteral("tool"), elfHeader(), true);
    QCOMPARE(Executable::kindOf(path), Executable::Kind::Binary);
    QVERIFY(Executable::isRunnable(path));
}

void TestExecutable::elfWithoutPermissionOrSuffixIsIgnored()
{
    const QString path = write(QStringLiteral("object.o"), elfHeader());
    QCOMPARE(Executable::kindOf(path), Executable::Kind::None);
}

void TestExecutable::sharedLibrariesAreIgnored()
{
    const QString path = write(QStringLiteral("libfoo.so.1"), elfHeader(), true);
    QCOMPARE(Executable::kindOf(path), Executable::Kind::None);
}

void TestExecutable::fakeProgramSuffixIsIgnored()
{
    const QString path = write(QStringLiteral("fake.x86_64"), "texto\n");
    QCOMPARE(Executable::kindOf(path), Executable::Kind::None);
}

void TestExecutable::directoriesAreIgnored()
{
    QVERIFY(QDir(m_root.path()).mkpath(QStringLiteral("folder.x86_64")));
    QCOMPARE(Executable::kindOf(m_root.filePath(QStringLiteral("folder.x86_64"))), Executable::Kind::None);
}

void TestExecutable::makeRunnableAddsOwnerPermission()
{
    const QString path = write(QStringLiteral("later.sh"), "#!/bin/sh\n");
    QVERIFY(!Executable::isRunnable(path));

    QString error;
    QVERIFY2(Executable::makeRunnable(path, &error), qPrintable(error));
    QVERIFY(Executable::isRunnable(path));
    QVERIFY(!Executable::makeRunnable(m_root.filePath(QStringLiteral("missing.sh")), &error));
    QVERIFY(!error.isEmpty());
}

void TestExecutable::runRefusesFilesWithoutPermission()
{
    const QString path = write(QStringLiteral("locked.sh"), "#!/bin/sh\n");
    QString error;
    QVERIFY(!Executable::run(path, &error));
    QVERIFY(!error.isEmpty());
}

void TestExecutable::runStartsTheProgramInItsFolder()
{
    const QString path = write(QStringLiteral("marker.sh"), "#!/bin/sh\npwd > marker.txt\n", true);
    QString error;
    QVERIFY2(Executable::run(path, &error), qPrintable(error));

    const QString marker = m_root.filePath(QStringLiteral("marker.txt"));
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(marker) && QFileInfo(marker).size() > 0, 3000);

    QFile file(marker);
    QVERIFY(file.open(QIODevice::ReadOnly));
    QCOMPARE(QFileInfo(QString::fromUtf8(file.readAll().trimmed())).canonicalFilePath(),
             QFileInfo(m_root.path()).canonicalFilePath());
}

QTEST_MAIN(TestExecutable)

#include "tst_executable.moc"
