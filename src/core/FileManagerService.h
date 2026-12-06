#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>

class FileManagerService : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.FileManager1")

public:
    struct Location {
        QUrl folder;
        QString selectName;

        bool operator==(const Location &other) const
        {
            return folder == other.folder && selectName == other.selectName;
        }
    };

    static constexpr int kMaxLocations = 16;

    explicit FileManagerService(QObject *parent = nullptr);

    bool registerOnBus();

    [[nodiscard]] bool isRegistered() const { return m_registered; }
    [[nodiscard]] static QString serviceName();
    [[nodiscard]] static QString objectPath();

    [[nodiscard]] static QList<Location> locationsForFolders(const QStringList &uris);
    [[nodiscard]] static QList<Location> locationsForItems(const QStringList &uris);

signals:
    void locationRequested(const QUrl &folder, const QString &selectName);

public slots:
    Q_SCRIPTABLE void ShowFolders(const QStringList &uris, const QString &startupId);
    Q_SCRIPTABLE void ShowItems(const QStringList &uris, const QString &startupId);
    Q_SCRIPTABLE void ShowItemProperties(const QStringList &uris, const QString &startupId);

private:
    void emitAll(const QList<Location> &locations);

    bool m_registered = false;
};
