#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVariantList>

namespace Archive {

struct Command
{
    QString program;
    QStringList arguments;
    QString workingDirectory;
    QByteArray input;

    [[nodiscard]] bool isValid() const { return !program.isEmpty(); }
};

[[nodiscard]] bool isArchiveName(const QString &fileName);
[[nodiscard]] bool isVolumeName(const QString &fileName);
[[nodiscard]] bool isZipName(const QString &fileName);
[[nodiscard]] QString baseNameWithoutSuffix(const QString &fileName);
[[nodiscard]] QString suffixForFormat(const QString &formatId);
[[nodiscard]] QVariantList availableFormats();
[[nodiscard]] bool supportsPassword(const QString &formatId);
[[nodiscard]] bool supportsVolumes(const QString &formatId);

[[nodiscard]] Command compressCommand(const QString &formatId, const QString &archivePath,
                                      const QStringList &names, const QString &workingDirectory,
                                      QString *error, const QString &password = QString(),
                                      int volumeMegabytes = 0);
[[nodiscard]] Command extractCommand(const QString &archivePath, const QString &destination,
                                     QString *error, const QString &password = QString(),
                                     bool encrypted = false);

}
