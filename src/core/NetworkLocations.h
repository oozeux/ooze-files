#pragma once

#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>
#include <QVector>

#include <functional>
#include <optional>

class QFileSystemWatcher;

namespace Network {

struct MountInfo
{
    QString dirName;
    QString path;
    QString scheme;
    QString host;
    QString share;
    QString user;
    QString prefix;

    [[nodiscard]] QString url() const;
    [[nodiscard]] QString key() const;
};

QString normalizeUrl(const QString &input, QString *error = nullptr);
QString defaultName(const QString &url);
QString iconFor(const QString &scheme);
QString schemeOf(const QString &url);
QString keyOf(const QString &url);
QString subPathOf(const QString &url);
QString withUser(const QString &url, const QString &user);
QStringList answersFor(const QString &scheme, const QString &user, const QString &password);
std::optional<MountInfo> parseMountDirName(const QString &dirName);
QString gvfsRoot();

// Equipo encontrado al explorar la red local (GVfs `network://`, normalmente por DNS-SD/Avahi).
struct DiscoveredServer
{
    QString name;
    QString url;
    QString scheme;
    QString host;
};

// Interpreta la salida de `gio list -l -a standard::target-uri network://`: solo se aceptan los protocolos
// admitidos con un nombre de equipo, sin duplicados.
QVector<DiscoveredServer> parseDiscovery(const QByteArray &output);

// Atributos con los que se identifica una contraseña en el llavero del sistema.
QStringList secretAttributes(const QString &key, const QString &user);

}

class NetworkService : public QObject
{
    Q_OBJECT

public:
    explicit NetworkService(const QString &root = Network::gvfsRoot(), QObject *parent = nullptr);

    void start();

    [[nodiscard]] bool available() const { return m_available; }
    [[nodiscard]] QString unavailableReason() const { return m_reason; }
    [[nodiscard]] QVector<Network::MountInfo> mounts() const { return m_mounts; }
    [[nodiscard]] std::optional<Network::MountInfo> findMount(const QString &url) const;

    void mount(const QString &url, const QString &user, const QString &password);
    void unmount(const QString &url);

    [[nodiscard]] bool discovering() const { return m_discovering; }
    void discover();

signals:
    void discoveringChanged();
    void discoveryFinished(const QVector<Network::DiscoveredServer> &servers, const QString &error);
    void mountsChanged();
    void mounted(const QString &url, const QString &path);
    void finished(const QString &message);
    void errorOccurred(const QString &url, const QString &message, bool needsCredentials);

private:
    void refresh();
    void scheduleRefresh();
    void ensureWatch();
    void runGio(const QStringList &arguments, const QStringList &answers,
                const std::function<void(int, const QString &)> &done);

    QString m_root;
    QVector<Network::MountInfo> m_mounts;
    QFileSystemWatcher *m_watcher = nullptr;
    QTimer m_refreshTimer;
    QString m_gio;
    QString m_reason;
    bool m_available = false;
    bool m_started = false;
    bool m_discovering = false;
};

// Contraseñas de ubicaciones de red en el llavero del sistema (Secret Service: GNOME Keyring, KWallet,
// KeePassXC…) mediante el programa `secret-tool` (paquete libsecret). Si no está instalado, `available()` es falso
// y nada se guarda: la contraseña nunca va a `config.json` ni a ningún otro archivo de la aplicación.
class NetworkSecrets : public QObject
{
    Q_OBJECT

public:
    explicit NetworkSecrets(QObject *parent = nullptr);

    [[nodiscard]] bool available() const { return !m_tool.isEmpty(); }

    // `done` recibe la contraseña, o una cadena vacía si no hay ninguna guardada.
    void lookup(const QString &key, const QString &user, const std::function<void(const QString &)> &done);
    // Sustituye lo guardado para esa ubicación (borra y escribe, en ese orden).
    void store(const QString &key, const QString &user, const QString &password, const QString &label);
    void clear(const QString &key);

private:
    void run(const QStringList &arguments, const QByteArray &input,
             const std::function<void(int, const QByteArray &)> &done);

    QString m_tool;
};
