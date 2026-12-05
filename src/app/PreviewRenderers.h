#pragma once

#include <QImage>
#include <QString>

#include <atomic>

QImage renderVideoThumbnail(const QString &path, int side, const std::atomic_bool &cancelled);
QImage renderPdfPreview(const QString &path, int side, const std::atomic_bool &cancelled);
