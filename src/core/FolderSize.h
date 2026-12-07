#pragma once

#include "core/CancelToken.h"

#include <QObject>
#include <QString>
#include <QThreadPool>

#include <functional>

namespace FolderSize {

struct Totals
{
    qint64 bytes = 0;
    qint64 onDisk = 0;
    int files = 0;
    int folders = 0;
};

constexpr int kProgressInterval = 256;

Totals compute(const QString &path, const CancelToken &token,
               const std::function<void(const Totals &)> &progress = {});

qint64 diskUsage(const QString &path);

}

class FolderSizeService : public QObject
{
    Q_OBJECT
public:
    explicit FolderSizeService(QObject *parent = nullptr);
    ~FolderSizeService() override;

    void start(const QString &path);
    void cancel();

    [[nodiscard]] bool isRunning() const { return m_running; }

signals:
    void progress(qint64 bytes, qint64 onDisk, int files, int folders);
    void finished(qint64 bytes, qint64 onDisk, int files, int folders);

private:
    QThreadPool m_pool;
    CancelTokenPtr m_token;
    quint64 m_generation = 0;
    bool m_running = false;
};
