#pragma once

#include <QQuickAsyncImageProvider>
#include <QThreadPool>

class FolderCoverProvider : public QQuickAsyncImageProvider
{
public:
    explicit FolderCoverProvider(int maxThreads = 2);
    ~FolderCoverProvider() override;

    QQuickImageResponse *requestImageResponse(const QString &id,
                                              const QSize &requestedSize) override;

private:
    QThreadPool m_pool;
};
