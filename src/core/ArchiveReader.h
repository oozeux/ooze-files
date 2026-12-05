#pragma once

#include "core/ArchiveIndex.h"

#include <QByteArray>
#include <QString>
#include <QVector>

#include <functional>
#include <memory>
#include <string>

class CancelToken;

namespace ArchiveReader {

using IndexPtr = std::shared_ptr<const ArchiveIndex::Index>;

struct ExtractRequest
{
    QByteArray archivePath;
    QVector<QByteArray> members;
    QByteArray base;
    QByteArray destination;
};

[[nodiscard]] inline std::string toStd(const QByteArray &bytes)
{
    return std::string(bytes.constData(), std::size_t(bytes.size()));
}

[[nodiscard]] inline QByteArray fromStd(const std::string &text)
{
    return QByteArray(text.data(), qsizetype(text.size()));
}

[[nodiscard]] IndexPtr loadIndex(const QByteArray &archivePath, CancelToken *token, QString *error);

void forget(const QByteArray &archivePath);

void setPassphrase(const QByteArray &archivePath, const QString &passphrase);

[[nodiscard]] bool takePassphraseRequest();

[[nodiscard]] qint64 totalSize(const ArchiveIndex::Index &index, const QVector<QByteArray> &members);

bool extractMembers(const ExtractRequest &request, CancelToken *token,
                    const std::function<void(qint64)> &progress, int *skipped, QString *error);

bool extractFile(const QByteArray &archivePath, const QByteArray &member,
                 const QByteArray &destinationFile, CancelToken *token, QString *error);

}
