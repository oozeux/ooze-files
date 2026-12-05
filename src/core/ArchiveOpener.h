#pragma once

#include "core/CancelToken.h"

#include <QObject>
#include <QString>
#include <QThreadPool>
#include <QUrl>

class ArchiveOpener : public QObject
{
    Q_OBJECT
public:
    explicit ArchiveOpener(QObject *parent = nullptr);
    ~ArchiveOpener() override;

    void open(const QUrl &member);
    void cancel();

    [[nodiscard]] bool busy() const { return m_busy; }

    [[nodiscard]] static QString cacheRoot();
    static void cleanStale();

    void finishTask(quint64 serial, const QString &path, const QString &error, bool cancelled);

signals:
    void started(const QString &name);
    void ready(const QString &localPath);
    void failed(const QString &message);

private:
    QThreadPool m_pool;
    CancelTokenPtr m_token;
    quint64 m_serial = 0;
    bool m_busy = false;
};
