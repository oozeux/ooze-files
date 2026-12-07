#include "core/NetworkLocations.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileSystemWatcher>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>
#include <functional>

namespace Network {

namespace {

const QStringList kSchemes = {QStringLiteral("smb"), QStringLiteral("nfs"), QStringLiteral("sftp"),
                              QStringLiteral("ftp"), QStringLiteral("dav"), QStringLiteral("davs")};

QString canonicalScheme(const QString &scheme)
{
    const QString lower = scheme.toLower();
    if (lower == QLatin1String("ssh"))
        return QStringLiteral("sftp");
    if (lower == QLatin1String("cifs"))
        return QStringLiteral("smb");
    if (lower == QLatin1String("webdav"))
        return QStringLiteral("dav");
    if (lower == QLatin1String("webdavs"))
        return QStringLiteral("davs");
    return lower;
}

QString cleanPath(QString path)
{
    while (path.endsWith(QLatin1Char('/')))
        path.chop(1);
    return path;
}

bool hostWholeMount(const QString &scheme)
{
    return scheme == QLatin1String("sftp") || scheme == QLatin1String("ftp")
        || scheme == QLatin1String("nfs");
}

}

QString gvfsRoot()
{
    const QString runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (runtime.isEmpty())
        return {};
    return runtime + QStringLiteral("/gvfs");
}

QString schemeOf(const QString &url)
{
    return canonicalScheme(QUrl(url).scheme());
}

QString normalizeUrl(const QString &input, QString *error)
{
    auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return QString();
    };

    QString text = input.trimmed();
    if (text.isEmpty())
        return fail(QCoreApplication::translate("Network", "Escribe la dirección del servidor."));

    if (text.startsWith(QLatin1String("\\\\"))) {
        text.replace(QLatin1Char('\\'), QLatin1Char('/'));
        text.prepend(QStringLiteral("smb:"));
    } else if (text.startsWith(QLatin1String("//"))) {
        text.prepend(QStringLiteral("smb:"));
    } else if (!text.contains(QLatin1String("://"))) {
        static const QRegularExpression nfsShort(QStringLiteral("^[^/:@\\s]+:/\\S*$"));
        if (!nfsShort.match(text).hasMatch())
            return fail(QCoreApplication::translate("Network", "Indica el protocolo: smb://, nfs://, sftp://, dav://, davs:// o ftp://."));
        const int colon = text.indexOf(QLatin1Char(':'));
        text = QStringLiteral("nfs://") + text.left(colon) + text.mid(colon + 1);
    }

    QUrl url(text, QUrl::StrictMode);
    if (!url.isValid())
        return fail(QCoreApplication::translate("Network", "La dirección no es válida."));

    const QString scheme = canonicalScheme(url.scheme());
    if (!kSchemes.contains(scheme))
        return fail(QCoreApplication::translate("Network", "Protocolo no admitido. Usa smb, nfs, sftp, dav, davs o ftp."));

    if (url.host().isEmpty())
        return fail(QCoreApplication::translate("Network", "Falta el nombre o la dirección del servidor."));

    if (!url.password().isEmpty())
        return fail(QCoreApplication::translate("Network", "No escribas la contraseña en la dirección; se pide aparte."));

    url.setScheme(scheme);
    url.setHost(url.host().toLower());
    url.setPath(cleanPath(url.path()));
    url.setQuery(QString());
    url.setFragment(QString());

    const QString result = url.toString(QUrl::FullyEncoded);
    if (result.size() > 300)
        return fail(QCoreApplication::translate("Network", "La dirección es demasiado larga."));
    return result;
}

QString keyOf(const QString &url)
{
    const QUrl parsed(url);
    const QString scheme = canonicalScheme(parsed.scheme());
    const QString host = parsed.host().toLower();
    const QString path = cleanPath(parsed.path(QUrl::FullyDecoded));

    if (hostWholeMount(scheme))
        return scheme + QStringLiteral("://") + host;

    if (scheme == QLatin1String("smb")) {
        const QStringList parts = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
        if (parts.isEmpty())
            return scheme + QStringLiteral("://") + host;
        return scheme + QStringLiteral("://") + host + QLatin1Char('/') + parts.first().toLower();
    }

    return scheme + QStringLiteral("://") + host + path;
}

QString subPathOf(const QString &url)
{
    const QUrl parsed(url);
    const QString scheme = canonicalScheme(parsed.scheme());
    const QString path = cleanPath(parsed.path(QUrl::FullyDecoded));

    if (scheme == QLatin1String("smb")) {
        const QStringList parts = path.split(QLatin1Char('/'), Qt::SkipEmptyParts);
        if (parts.size() <= 1)
            return {};
        return QLatin1Char('/') + parts.mid(1).join(QLatin1Char('/'));
    }

    if (hostWholeMount(scheme))
        return path;

    return {};
}

QString withUser(const QString &url, const QString &user)
{
    QUrl parsed(url);
    if (!user.trimmed().isEmpty())
        parsed.setUserName(user.trimmed());
    return parsed.toString(QUrl::FullyEncoded);
}

QString defaultName(const QString &url)
{
    const QUrl parsed(url);
    const QString scheme = canonicalScheme(parsed.scheme());
    const QString host = parsed.host();
    const QStringList parts = cleanPath(parsed.path(QUrl::FullyDecoded)).split(QLatin1Char('/'), Qt::SkipEmptyParts);

    if (scheme == QLatin1String("smb") && !parts.isEmpty())
        return QCoreApplication::translate("Network", "%1 en %2").arg(parts.first(), host);

    if (!parts.isEmpty() && scheme != QLatin1String("sftp") && scheme != QLatin1String("ftp"))
        return QCoreApplication::translate("Network", "%1 en %2").arg(parts.last(), host);

    return host;
}

QString iconFor(const QString &scheme)
{
    if (scheme == QLatin1String("sftp") || scheme == QLatin1String("ftp"))
        return QStringLiteral("network-server");
    return QStringLiteral("folder-remote");
}

QStringList answersFor(const QString &scheme, const QString &user, const QString &password)
{
    if (user.trimmed().isEmpty() && password.isEmpty())
        return {};

    if (scheme == QLatin1String("smb"))
        return {QString(), password};
    return {password};
}

QString MountInfo::url() const
{
    QUrl result;
    result.setHost(host);

    if (scheme == QLatin1String("smb")) {
        result.setScheme(scheme);
        if (!share.isEmpty())
            result.setPath(QLatin1Char('/') + share);
    } else if (scheme == QLatin1String("dav") || scheme == QLatin1String("davs")) {
        result.setScheme(scheme);
        if (!prefix.isEmpty())
            result.setPath(prefix);
    } else {
        result.setScheme(scheme);
    }

    if (!user.isEmpty())
        result.setUserName(user);
    return result.toString(QUrl::FullyEncoded);
}

QString MountInfo::key() const
{
    QUrl plain(url());
    plain.setUserName(QString());
    return keyOf(plain.toString(QUrl::FullyEncoded));
}

std::optional<MountInfo> parseMountDirName(const QString &dirName)
{
    const int colon = dirName.indexOf(QLatin1Char(':'));
    if (colon <= 0)
        return std::nullopt;

    QString type = dirName.left(colon);
    QString scheme;
    if (type == QLatin1String("smb-share") || type == QLatin1String("smb-server"))
        scheme = QStringLiteral("smb");
    else if (type == QLatin1String("sftp") || type == QLatin1String("ftp")
             || type == QLatin1String("nfs") || type == QLatin1String("dav")
             || type == QLatin1String("davs"))
        scheme = type;
    else
        return std::nullopt;

    MountInfo info;
    info.dirName = dirName;
    info.scheme = scheme;

    const QStringList pairs = dirName.mid(colon + 1).split(QLatin1Char(','), Qt::SkipEmptyParts);
    bool ssl = false;
    for (const QString &pair : pairs) {
        const int eq = pair.indexOf(QLatin1Char('='));
        if (eq <= 0)
            continue;
        const QString name = pair.left(eq);
        const QString value = QUrl::fromPercentEncoding(pair.mid(eq + 1).toUtf8());
        if (name == QLatin1String("server") || name == QLatin1String("host"))
            info.host = value.toLower();
        else if (name == QLatin1String("share"))
            info.share = value;
        else if (name == QLatin1String("user"))
            info.user = value;
        else if (name == QLatin1String("prefix"))
            info.prefix = value;
        else if (name == QLatin1String("ssl"))
            ssl = value == QLatin1String("true");
    }

    if (info.host.isEmpty())
        return std::nullopt;
    if (scheme == QLatin1String("dav") && ssl)
        info.scheme = QStringLiteral("davs");
    return info;
}


QVector<DiscoveredServer> parseDiscovery(const QByteArray &output)
{
    static const QRegularExpression targetUri(QStringLiteral("standard::target-uri=(\\S+)"));
    constexpr int kMaxDiscovered = 64;

    QVector<DiscoveredServer> found;
    QStringList seen;
    const QStringList lines = QString::fromUtf8(output).split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QRegularExpressionMatch match = targetUri.match(line);
        if (!match.hasMatch())
            continue;

        const QString url = normalizeUrl(match.captured(1));
        if (url.isEmpty())
            continue;

        const QString key = keyOf(url);
        if (seen.contains(key))
            continue;
        seen.append(key);

        DiscoveredServer server;
        server.url = url;
        server.scheme = schemeOf(url);
        server.host = QUrl(url).host();
        server.name = defaultName(url);
        found.append(server);
        if (found.size() >= kMaxDiscovered)
            break;
    }

    std::sort(found.begin(), found.end(), [](const DiscoveredServer &a, const DiscoveredServer &b) {
        const int byHost = a.host.compare(b.host, Qt::CaseInsensitive);
        return byHost != 0 ? byHost < 0 : a.scheme < b.scheme;
    });
    return found;
}

QStringList secretAttributes(const QString &key, const QString &user)
{
    QStringList attributes = {QStringLiteral("application"), QStringLiteral("ooze-files"),
                              QStringLiteral("key"), key};
    if (!user.isEmpty())
        attributes << QStringLiteral("user") << user;
    return attributes;
}

}

NetworkService::NetworkService(const QString &root, QObject *parent)
    : QObject(parent)
    , m_root(root)
{
    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(200);
    connect(&m_refreshTimer, &QTimer::timeout, this, &NetworkService::refresh);
}

void NetworkService::start()
{
    if (m_started)
        return;
    m_started = true;

    m_gio = QStandardPaths::findExecutable(QStringLiteral("gio"));
    if (m_gio.isEmpty()) {
        m_reason = tr("Falta el programa «gio» (paquete glib2) y GVfs para montar ubicaciones de red.");
        return;
    }
    if (m_root.isEmpty()) {
        m_reason = tr("No se encontró el directorio de ejecución del usuario (XDG_RUNTIME_DIR).");
        return;
    }

    m_available = true;
    m_watcher = new QFileSystemWatcher(this);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, this, &NetworkService::scheduleRefresh);
    ensureWatch();
    refresh();
}

void NetworkService::ensureWatch()
{
    if (m_watcher && QDir(m_root).exists() && !m_watcher->directories().contains(m_root))
        m_watcher->addPath(m_root);
}

void NetworkService::scheduleRefresh()
{
    m_refreshTimer.start();
}

void NetworkService::refresh()
{
    ensureWatch();

    QVector<Network::MountInfo> found;
    const QDir dir(m_root);
    const QStringList names = dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System);
    for (const QString &name : names) {
        std::optional<Network::MountInfo> info = Network::parseMountDirName(name);
        if (!info)
            continue;
        info->path = dir.filePath(name);
        found.append(*info);
    }

    std::sort(found.begin(), found.end(), [](const Network::MountInfo &a, const Network::MountInfo &b) {
        return a.dirName.compare(b.dirName, Qt::CaseInsensitive) < 0;
    });

    bool changed = found.size() != m_mounts.size();
    for (int i = 0; !changed && i < found.size(); ++i)
        changed = found.at(i).dirName != m_mounts.at(i).dirName;

    m_mounts = found;
    if (changed)
        emit mountsChanged();
}

std::optional<Network::MountInfo> NetworkService::findMount(const QString &url) const
{
    const QString key = Network::keyOf(url);
    for (const Network::MountInfo &info : m_mounts) {
        if (info.key() == key)
            return info;
    }
    return std::nullopt;
}

void NetworkService::runGio(const QStringList &arguments, const QStringList &answers,
                            const std::function<void(int, const QString &)> &done)
{
    auto *process = new QProcess(this);
    process->setProgram(m_gio);
    process->setArguments(arguments);
    process->setProcessChannelMode(QProcess::SeparateChannels);

    auto *timeout = new QTimer(process);
    timeout->setSingleShot(true);
    timeout->setInterval(60000);
    connect(timeout, &QTimer::timeout, process, &QProcess::kill);

    connect(process, &QProcess::finished, this,
            [this, process, done](int code, QProcess::ExitStatus status) {
                QString message = QString::fromLocal8Bit(process->readAllStandardError()).trimmed();
                if (status != QProcess::NormalExit)
                    message = tr("La operación tardó demasiado y se canceló.");
                process->deleteLater();
                ensureWatch();
                refresh();
                done(status == QProcess::NormalExit ? code : -1, message);
            });
    connect(process, &QProcess::errorOccurred, this, [this, process, done](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        done(-1, tr("No se pudo ejecutar «gio»."));
    });

    process->start();
    timeout->start();
    if (!answers.isEmpty())
        process->write(answers.join(QLatin1Char('\n')).toLocal8Bit() + '\n');
    process->closeWriteChannel();
}

void NetworkService::mount(const QString &url, const QString &user, const QString &password)
{
    if (!m_available) {
        emit errorOccurred(url, m_reason, false);
        return;
    }

    if (const std::optional<Network::MountInfo> existing = findMount(url)) {
        emit mounted(url, existing->path);
        return;
    }

    const QString scheme = Network::schemeOf(url);
    const QString target = Network::withUser(url, user);
    runGio({QStringLiteral("mount"), target}, Network::answersFor(scheme, user, password),
           [this, url](int code, const QString &message) {
               const std::optional<Network::MountInfo> info = findMount(url);
               if (info) {
                   emit mounted(url, info->path);
                   return;
               }

               static const QRegularExpression auth(
                   QStringLiteral("password|authenticat|credential|permission denied|logon|login|access denied"),
                   QRegularExpression::CaseInsensitiveOption);
               const bool needs = code != 0 && auth.match(message).hasMatch();
               emit errorOccurred(url, message.isEmpty() ? tr("No se pudo conectar.") : message, needs);
           });
}

void NetworkService::unmount(const QString &url)
{
    const std::optional<Network::MountInfo> info = findMount(url);
    if (!m_available || !info)
        return;

    runGio({QStringLiteral("mount"), QStringLiteral("-u"), info->url()}, {},
           [this, url](int code, const QString &message) {
               if (code == 0)
                   emit finished(tr("Desconectado"));
               else
                   emit errorOccurred(url, message.isEmpty() ? tr("No se pudo desconectar.") : message, false);
           });
}

void NetworkService::discover()
{
    if (m_discovering)
        return;

    if (!m_available) {
        emit discoveryFinished({}, m_reason);
        return;
    }

    m_discovering = true;
    emit discoveringChanged();

    auto *process = new QProcess(this);
    process->setProgram(m_gio);
    process->setArguments({QStringLiteral("list"), QStringLiteral("-l"), QStringLiteral("-a"),
                           QStringLiteral("standard::target-uri"), QStringLiteral("network://")});
    process->setProcessChannelMode(QProcess::SeparateChannels);

    auto *timeout = new QTimer(process);
    timeout->setSingleShot(true);
    timeout->setInterval(20000);
    connect(timeout, &QTimer::timeout, process, &QProcess::kill);

    auto finish = [this](const QVector<Network::DiscoveredServer> &servers, const QString &error) {
        m_discovering = false;
        emit discoveringChanged();
        emit discoveryFinished(servers, error);
    };

    connect(process, &QProcess::finished, this,
            [process, finish](int code, QProcess::ExitStatus status) {
                const QByteArray out = process->readAllStandardOutput();
                const QString err = QString::fromLocal8Bit(process->readAllStandardError()).trimmed();
                process->deleteLater();

                const QVector<Network::DiscoveredServer> servers = Network::parseDiscovery(out);
                QString error;
                if (status != QProcess::NormalExit)
                    error = tr("La búsqueda tardó demasiado y se canceló.");
                else if (servers.isEmpty() && code != 0)
                    error = tr("No se pudo explorar la red. Hacen falta GVfs con «gvfs-dnssd» y el servicio Avahi.");
                finish(servers, error);
            });
    connect(process, &QProcess::errorOccurred, this, [process, finish](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        finish({}, tr("No se pudo ejecutar «gio»."));
    });

    process->start();
    timeout->start();
    process->closeWriteChannel();
}

NetworkSecrets::NetworkSecrets(QObject *parent)
    : QObject(parent)
    , m_tool(QStandardPaths::findExecutable(QStringLiteral("secret-tool")))
{
}

void NetworkSecrets::run(const QStringList &arguments, const QByteArray &input,
                         const std::function<void(int, const QByteArray &)> &done)
{
    auto *process = new QProcess(this);
    process->setProgram(m_tool);
    process->setArguments(arguments);
    process->setProcessChannelMode(QProcess::SeparateChannels);

    // El llavero puede pedir desbloqueo al usuario; se espera un tiempo razonable.
    auto *timeout = new QTimer(process);
    timeout->setSingleShot(true);
    timeout->setInterval(30000);
    connect(timeout, &QTimer::timeout, process, &QProcess::kill);

    connect(process, &QProcess::finished, this,
            [process, done](int code, QProcess::ExitStatus status) {
                const QByteArray out = process->readAllStandardOutput();
                process->deleteLater();
                if (done)
                    done(status == QProcess::NormalExit ? code : -1, out);
            });
    connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
        if (error != QProcess::FailedToStart)
            return;
        process->deleteLater();
        if (done)
            done(-1, {});
    });

    process->start();
    timeout->start();
    // La contraseña viaja solo por la entrada estándar: nunca en los argumentos, que otros procesos pueden leer.
    if (!input.isEmpty())
        process->write(input);
    process->closeWriteChannel();
}

void NetworkSecrets::lookup(const QString &key, const QString &user,
                            const std::function<void(const QString &)> &done)
{
    if (!available() || user.isEmpty()) {
        done(QString());
        return;
    }

    QStringList arguments{QStringLiteral("lookup")};
    arguments << Network::secretAttributes(key, user);
    run(arguments, {}, [done](int code, const QByteArray &out) {
        if (code != 0) {
            done(QString());
            return;
        }
        QString password = QString::fromUtf8(out);
        if (password.endsWith(QLatin1Char('\n')))
            password.chop(1);
        if (password.endsWith(QLatin1Char('\r')))
            password.chop(1);
        done(password);
    });
}

void NetworkSecrets::store(const QString &key, const QString &user, const QString &password,
                           const QString &label)
{
    if (!available() || user.isEmpty() || password.isEmpty())
        return;

    QStringList storeArguments{QStringLiteral("store"), QStringLiteral("--label=") + label};
    storeArguments << Network::secretAttributes(key, user);
    const QByteArray secret = password.toUtf8();

    // Primero se borra lo anterior de esa ubicación (otro usuario u otra contraseña) y después se escribe.
    QStringList clearArguments{QStringLiteral("clear")};
    clearArguments << Network::secretAttributes(key, QString());
    run(clearArguments, {}, [this, storeArguments, secret](int, const QByteArray &) {
        run(storeArguments, secret, {});
    });
}

void NetworkSecrets::clear(const QString &key)
{
    if (!available())
        return;

    QStringList arguments{QStringLiteral("clear")};
    arguments << Network::secretAttributes(key, QString());
    run(arguments, {}, {});
}
