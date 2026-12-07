#include "core/Executable.h"

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QProcess>

namespace {
bool hasElfMagic(const QByteArray &head)
{
    return head.size() >= 4
        && static_cast<unsigned char>(head.at(0)) == 0x7f
        && head.at(1) == 'E'
        && head.at(2) == 'L'
        && head.at(3) == 'F';
}

bool isSharedLibrary(const QString &lowerName)
{
    return lowerName.endsWith(QLatin1String(".so")) || lowerName.contains(QLatin1String(".so."));
}

bool hasProgramSuffix(const QString &lowerName)
{
    return lowerName.endsWith(QLatin1String(".x86_64"))
        || lowerName.endsWith(QLatin1String(".appimage"));
}
}

namespace Executable {

Kind kindOf(const QString &path)
{
    const QFileInfo info(path);
    if (!info.isFile())
        return Kind::None;

    const QString lowerName = info.fileName().toLower();
    if (isSharedLibrary(lowerName))
        return Kind::None;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return Kind::None;

    const QByteArray head = file.read(4);
    if (head.startsWith("#!"))
        return Kind::Script;

    if (hasElfMagic(head) && (info.isExecutable() || hasProgramSuffix(lowerName)))
        return Kind::Binary;

    return Kind::None;
}

bool isRunnable(const QString &path)
{
    return QFileInfo(path).isExecutable();
}

bool run(const QString &path, QString *error)
{
    const QFileInfo info(path);
    if (!info.isExecutable()) {
        if (error)
            *error = QCoreApplication::translate("Ooze", "No tiene permiso de ejecución");
        return false;
    }

    QProcess process;
    process.setProgram(info.absoluteFilePath());
    process.setWorkingDirectory(info.absolutePath());
    process.setStandardInputFile(QProcess::nullDevice());
    process.setStandardOutputFile(QProcess::nullDevice());
    process.setStandardErrorFile(QProcess::nullDevice());

    if (!process.startDetached()) {
        if (error)
            *error = QCoreApplication::translate("Ooze", "No se pudo ejecutar %1: %2")
                         .arg(info.fileName(), process.errorString());
        return false;
    }
    return true;
}

bool makeRunnable(const QString &path, QString *error)
{
    const QFileInfo info(path);
    if (!info.isFile()) {
        if (error)
            *error = QCoreApplication::translate("Ooze", "El archivo no existe");
        return false;
    }

    const QFile::Permissions permissions = QFile::permissions(path) | QFile::ExeOwner;
    if (!QFile::setPermissions(path, permissions)) {
        if (error)
            *error = QCoreApplication::translate("Ooze", "No se pudo cambiar el permiso de %1").arg(info.fileName());
        return false;
    }
    return true;
}

}
