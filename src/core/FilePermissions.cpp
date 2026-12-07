#include "core/FilePermissions.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

namespace FilePermissions {

int modeOf(const QString &path)
{
    struct stat st;
    if (::stat(QFile::encodeName(path).constData(), &st) != 0)
        return -1;
    return int(st.st_mode) & kAllBits;
}

bool setMode(const QString &path, int mode, QString *error)
{
    const QByteArray encoded = QFile::encodeName(path);
    struct stat st;
    if (::stat(encoded.constData(), &st) != 0
        || ::chmod(encoded.constData(), mode_t((st.st_mode & 07777 & ~mode_t(kAllBits)) | mode_t(mode & kAllBits))) != 0) {
        if (error)
            *error = QCoreApplication::translate("Ooze", "No se pudo cambiar el permiso de %1")
                         .arg(QFileInfo(path).fileName());
        return false;
    }
    return true;
}

bool setExecutable(const QString &path, bool enabled, QString *error)
{
    const int current = modeOf(path);
    if (current < 0) {
        if (error)
            *error = QCoreApplication::translate("Ooze", "No se pudo cambiar el permiso de %1")
                         .arg(QFileInfo(path).fileName());
        return false;
    }
    const int next = enabled ? (current | kOwnerExecute) : (current & ~kAllExecute);
    return setMode(path, next, error);
}

bool canChange(const QString &path)
{
    struct stat st;
    if (::stat(QFile::encodeName(path).constData(), &st) != 0)
        return false;
    const uid_t user = ::geteuid();
    return user == 0 || st.st_uid == user;
}

QString symbolic(int mode)
{
    static const int bits[] = {kOwnerRead,  kOwnerWrite,  kOwnerExecute, kGroupRead, kGroupWrite,
                               kGroupExecute, kOtherRead, kOtherWrite,   kOtherExecute};
    static const char letters[] = {'r', 'w', 'x'};

    QString text;
    text.reserve(9);
    for (int i = 0; i < 9; ++i)
        text.append((mode & bits[i]) ? QLatin1Char(letters[i % 3]) : QLatin1Char('-'));
    return text;
}

QString octal(int mode)
{
    return QStringLiteral("%1").arg(mode & kAllBits, 3, 8, QLatin1Char('0'));
}

}
