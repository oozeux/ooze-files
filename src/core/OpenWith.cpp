#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>

#include "core/OpenWith.h"

#include "core/FileIcons.h"

#include <QMimeDatabase>
#include <QMimeType>
#include <QHash>
#include <QSet>
#include <QStringList>
#include <QVector>
#include <QVariantMap>

#include <algorithm>
#include <memory>
#include <QCoreApplication>

namespace {

struct Category
{
    const char *id;
    const char *label;
    QStringList mimes;
};

const QVector<Category> &categories()
{
    static const QVector<Category> list = {
        {"folders", "Carpetas", {QStringLiteral("inode/directory")}},
        {"text", "Texto", {QStringLiteral("text/plain"), QStringLiteral("text/markdown")}},
        {"images", "Imágenes",
         {QStringLiteral("image/png"), QStringLiteral("image/jpeg"), QStringLiteral("image/gif"),
          QStringLiteral("image/webp"), QStringLiteral("image/svg+xml"),
          QStringLiteral("image/bmp"), QStringLiteral("image/tiff"),
          QStringLiteral("image/avif")}},
        {"video", "Vídeo",
         {QStringLiteral("video/mp4"), QStringLiteral("video/x-matroska"),
          QStringLiteral("video/webm"), QStringLiteral("video/quicktime"),
          QStringLiteral("video/x-msvideo"), QStringLiteral("video/mpeg")}},
        {"audio", "Audio",
         {QStringLiteral("audio/mpeg"), QStringLiteral("audio/flac"), QStringLiteral("audio/ogg"),
          QStringLiteral("audio/x-wav"), QStringLiteral("audio/mp4"),
          QStringLiteral("audio/x-opus+ogg")}},
        {"documents", "Documentos PDF y libros",
         {QStringLiteral("application/pdf"), QStringLiteral("application/epub+zip")}},
        {"archives", "Archivos comprimidos",
         {QStringLiteral("application/zip"), QStringLiteral("application/x-tar"),
          QStringLiteral("application/gzip"), QStringLiteral("application/x-7z-compressed"),
          QStringLiteral("application/vnd.rar")}},
        {"web", "Navegador web",
         {QStringLiteral("text/html"), QStringLiteral("x-scheme-handler/http"),
          QStringLiteral("x-scheme-handler/https")}},
    };
    return list;
}

struct ListDeleter
{
    void operator()(GList *list) const { g_list_free_full(list, g_object_unref); }
};

using AppList = std::unique_ptr<GList, ListDeleter>;

QStringList mimeChain(const QString &mime)
{
    QStringList chain{mime};
    const QMimeType type = QMimeDatabase().mimeTypeForName(mime);
    if (type.isValid()) {
        for (const QString &ancestor : type.allAncestors()) {
            if (ancestor != QLatin1String("application/octet-stream") && !chain.contains(ancestor))
                chain.append(ancestor);
        }
    }
    if (mime.startsWith(QLatin1String("text/")) && !chain.contains(QLatin1String("text/plain")))
        chain.append(QStringLiteral("text/plain"));
    return chain;
}

QString defaultIdFor(const QByteArray &type)
{
    QString id;
    if (GAppInfo *info = g_app_info_get_default_for_type(type.constData(), FALSE)) {
        if (const char *raw = g_app_info_get_id(info))
            id = QString::fromUtf8(raw);
        g_object_unref(info);
    }
    return id;
}

bool isListable(GAppInfo *info, bool allowNoDisplay)
{
    if (g_app_info_should_show(info))
        return true;
    if (!allowNoDisplay || !G_IS_DESKTOP_APP_INFO(info))
        return false;
    GDesktopAppInfo *desktop = G_DESKTOP_APP_INFO(info);
    return g_desktop_app_info_get_nodisplay(desktop) && g_desktop_app_info_get_show_in(desktop, nullptr);
}

void appendApps(GList *apps, QSet<QString> &seen, QList<QVariantMap> &out, bool allowNoDisplay = false)
{
    for (GList *node = apps; node; node = node->next) {
        GAppInfo *info = G_APP_INFO(node->data);
        const char *id = g_app_info_get_id(info);
        if (!id || !isListable(info, allowNoDisplay))
            continue;

        const QString appId = QString::fromUtf8(id);
        if (seen.contains(appId))
            continue;
        seen.insert(appId);

        QVariantMap entry;
        entry.insert(QStringLiteral("id"), appId);
        entry.insert(QStringLiteral("name"), QString::fromUtf8(g_app_info_get_display_name(info)));
        out.append(entry);
    }
}


QString iconSpecFor(GAppInfo *info)
{
    GIcon *icon = g_app_info_get_icon(info);
    if (!icon)
        return {};

    if (G_IS_THEMED_ICON(icon)) {
        const gchar *const *names = g_themed_icon_get_names(G_THEMED_ICON(icon));
        return names && names[0] ? QString::fromUtf8(names[0]) : QString();
    }

    if (G_IS_FILE_ICON(icon)) {
        GFile *file = g_file_icon_get_file(G_FILE_ICON(icon));
        char *path = file ? g_file_get_path(file) : nullptr;
        const QString spec = path ? FileIcons::absoluteSpec(QString::fromUtf8(path)) : QString();
        g_free(path);
        return spec;
    }

    return {};
}

QStringList groupsFor(const QString &categories)
{
    struct Group
    {
        const char *id;
        QStringList tags;
    };

    static const QVector<Group> groups = {
        {"games", {QStringLiteral("Game")}},
        {"development", {QStringLiteral("Development"), QStringLiteral("IDE"),
                         QStringLiteral("Debugger"), QStringLiteral("WebDevelopment")}},
        {"office", {QStringLiteral("Office"), QStringLiteral("WordProcessor"),
                    QStringLiteral("Spreadsheet"), QStringLiteral("Presentation"),
                    QStringLiteral("Calendar"), QStringLiteral("Email")}},
        {"graphics", {QStringLiteral("Graphics"), QStringLiteral("2DGraphics"),
                      QStringLiteral("3DGraphics"), QStringLiteral("RasterGraphics"),
                      QStringLiteral("VectorGraphics"), QStringLiteral("Photography")}},
        {"media", {QStringLiteral("AudioVideo"), QStringLiteral("Audio"),
                   QStringLiteral("Video"), QStringLiteral("Player"),
                   QStringLiteral("Recorder"), QStringLiteral("Music")}},
        {"internet", {QStringLiteral("Network"), QStringLiteral("WebBrowser"),
                      QStringLiteral("Chat"), QStringLiteral("InstantMessaging"),
                      QStringLiteral("FileTransfer"), QStringLiteral("P2P")}},
        {"utilities", {QStringLiteral("Utility"), QStringLiteral("TextEditor"),
                       QStringLiteral("Archiving"), QStringLiteral("System"),
                       QStringLiteral("Settings"), QStringLiteral("TerminalEmulator"),
                       QStringLiteral("FileManager"), QStringLiteral("Viewer")}},
    };

    const QStringList tags = categories.split(QLatin1Char(';'), Qt::SkipEmptyParts);
    QStringList result;
    for (const Group &group : groups) {
        for (const QString &tag : group.tags) {
            if (tags.contains(tag)) {
                result.append(QString::fromLatin1(group.id));
                break;
            }
        }
    }
    return result;
}

QVariantMap describeApp(GAppInfo *info)
{
    const QString appId = QString::fromUtf8(g_app_info_get_id(info));

    QString genericName;
    QString categories;
    QStringList keywords;
    if (G_IS_DESKTOP_APP_INFO(info)) {
        GDesktopAppInfo *desktop = G_DESKTOP_APP_INFO(info);
        if (const char *generic = g_desktop_app_info_get_generic_name(desktop))
            genericName = QString::fromUtf8(generic);
        if (const char *raw = g_desktop_app_info_get_categories(desktop))
            categories = QString::fromUtf8(raw);
        if (const char *const *words = g_desktop_app_info_get_keywords(desktop)) {
            for (int i = 0; words[i]; ++i)
                keywords.append(QString::fromUtf8(words[i]));
        }
    }

    QString comment;
    if (const char *description = g_app_info_get_description(info))
        comment = QString::fromUtf8(description);

    QString executable;
    if (const char *raw = g_app_info_get_executable(info))
        executable = QString::fromUtf8(raw).section(QLatin1Char('/'), -1);

    QString desktopId = appId;
    if (desktopId.endsWith(QLatin1String(".desktop")))
        desktopId.chop(8);

    const QString name = QString::fromUtf8(g_app_info_get_display_name(info));

    QVariantMap entry;
    entry.insert(QStringLiteral("id"), appId);
    entry.insert(QStringLiteral("desktopId"), desktopId);
    entry.insert(QStringLiteral("name"), name);
    entry.insert(QStringLiteral("genericName"), genericName);
    entry.insert(QStringLiteral("comment"), comment);
    entry.insert(QStringLiteral("icon"), iconSpecFor(info));
    entry.insert(QStringLiteral("groups"), groupsFor(categories));
    entry.insert(QStringLiteral("search"),
                 (name + QLatin1Char(' ') + genericName + QLatin1Char(' ') + keywords.join(QLatin1Char(' '))
                  + QLatin1Char(' ') + executable + QLatin1Char(' ') + desktopId)
                     .toLower());
    return entry;
}

GAppInfo *findApp(const AppList &all, const QString &appId)
{
    for (GList *node = all.get(); node; node = node->next) {
        GAppInfo *info = G_APP_INFO(node->data);
        const char *id = g_app_info_get_id(info);
        if (id && appId == QString::fromUtf8(id))
            return info;
    }
    return nullptr;
}

}

QVariantList OpenWith::defaultAppStates()
{
    QVariantList states;

    for (const Category &category : categories()) {
        QVariantList apps;
        QSet<QString> seen;

        for (const QString &mime : category.mimes) {
            const QVariantList forMime = appsForMime(mime);
            for (const QVariant &value : forMime) {
                const QVariantMap app = value.toMap();
                const QString id = app.value(QStringLiteral("id")).toString();
                if (seen.contains(id))
                    continue;
                seen.insert(id);

                QVariantMap entry;
                entry.insert(QStringLiteral("id"), id);
                entry.insert(QStringLiteral("name"), app.value(QStringLiteral("name")));
                apps.append(entry);
            }
        }

        std::sort(apps.begin(), apps.end(), [](const QVariant &a, const QVariant &b) {
            return a.toMap().value(QStringLiteral("name")).toString().compare(
                       b.toMap().value(QStringLiteral("name")).toString(), Qt::CaseInsensitive)
                < 0;
        });

        QString currentId;
        QString currentName;
        const QByteArray first = category.mimes.first().toUtf8();
        if (GAppInfo *current = g_app_info_get_default_for_type(first.constData(), FALSE)) {
            if (const char *id = g_app_info_get_id(current))
                currentId = QString::fromUtf8(id);
            currentName = QString::fromUtf8(g_app_info_get_display_name(current));
            g_object_unref(current);
        }

        QVariantMap state;
        state.insert(QStringLiteral("id"), QString::fromLatin1(category.id));
        state.insert(QStringLiteral("label"), QString::fromUtf8(category.label));
        state.insert(QStringLiteral("appId"), currentId);
        state.insert(QStringLiteral("appName"), currentName);
        state.insert(QStringLiteral("apps"), apps);
        states.append(state);
    }

    return states;
}

bool OpenWith::setDefault(const QString &categoryId, const QString &appId, QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    const Category *category = nullptr;
    for (const Category &candidate : categories()) {
        if (categoryId == QLatin1String(candidate.id))
            category = &candidate;
    }

    if (!category)
        return fail(QCoreApplication::translate("Ooze", "Categoría desconocida"));

    const AppList all(g_app_info_get_all());
    GAppInfo *target = nullptr;
    for (GList *node = all.get(); node; node = node->next) {
        GAppInfo *info = G_APP_INFO(node->data);
        const char *id = g_app_info_get_id(info);
        if (id && appId == QString::fromUtf8(id)) {
            target = info;
            break;
        }
    }

    if (!target)
        return fail(QCoreApplication::translate("Ooze", "La aplicación ya no está disponible"));

    bool any = false;
    QString firstError;
    for (const QString &mime : category->mimes) {
        const QByteArray type = mime.toUtf8();
        GError *gerror = nullptr;
        if (g_app_info_set_as_default_for_type(target, type.constData(), &gerror)) {
            any = true;
        } else if (gerror) {
            if (firstError.isEmpty())
                firstError = QString::fromUtf8(gerror->message);
            g_error_free(gerror);
        }
    }

    if (!any)
        return fail(firstError.isEmpty() ? QCoreApplication::translate("Ooze", "No se pudo guardar la preferencia")
                                         : firstError);

    return true;
}

QVariantList OpenWith::appsForMime(const QString &mime)
{
    QVariantList result;
    if (mime.isEmpty())
        return result;

    QSet<QString> seen;
    QList<QVariantMap> entries;
    for (const QString &candidate : mimeChain(mime)) {
        const QByteArray type = candidate.toUtf8();
        const AppList exact(g_app_info_get_all_for_type(type.constData()));
        appendApps(exact.get(), seen, entries, true);
        const AppList fallback(g_app_info_get_fallback_for_type(type.constData()));
        appendApps(fallback.get(), seen, entries);
    }

    const QString defaultId = defaultIdFor(mime.toUtf8());
    for (QVariantMap entry : entries) {
        const bool isDefault = entry.value(QStringLiteral("id")).toString() == defaultId;
        entry.insert(QStringLiteral("isDefault"), isDefault);
        if (isDefault)
            result.prepend(entry);
        else
            result.append(entry);
    }

    return result;
}

QVariantList OpenWith::catalog(const QString &mime)
{
    if (mime.isEmpty())
        return {};

    const AppList all(g_app_info_get_all());
    QHash<QString, GAppInfo *> index;
    for (GList *node = all.get(); node; node = node->next) {
        GAppInfo *info = G_APP_INFO(node->data);
        if (const char *id = g_app_info_get_id(info))
            index.insert(QString::fromUtf8(id), info);
    }

    QVariantList result;
    QSet<QString> placed;

    const auto add = [&](const QVariantList &source, bool recommended) {
        for (const QVariant &value : source) {
            const QVariantMap base = value.toMap();
            const QString id = base.value(QStringLiteral("id")).toString();
            GAppInfo *info = index.value(id, nullptr);
            if (!info || placed.contains(id))
                continue;
            placed.insert(id);

            QVariantMap entry = describeApp(info);
            entry.insert(QStringLiteral("isDefault"), base.value(QStringLiteral("isDefault")).toBool());
            entry.insert(QStringLiteral("recommended"), recommended);
            result.append(entry);
        }
    };

    add(appsForMime(mime), true);
    add(otherApps(mime), false);
    return result;
}

bool OpenWith::setDefaultForMime(const QString &mime, const QString &appId, QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    if (mime.isEmpty() || appId.isEmpty())
        return fail(QCoreApplication::translate("Ooze", "No se pudo guardar la preferencia"));

    const AppList all(g_app_info_get_all());
    GAppInfo *target = findApp(all, appId);
    if (!target)
        return fail(QCoreApplication::translate("Ooze", "La aplicación ya no está disponible"));

    const QByteArray type = mime.toUtf8();
    GError *gerror = nullptr;
    if (!g_app_info_set_as_default_for_type(target, type.constData(), &gerror)) {
        const QString message = gerror ? QString::fromUtf8(gerror->message)
                                       : QCoreApplication::translate("Ooze", "No se pudo guardar la preferencia");
        if (gerror)
            g_error_free(gerror);
        return fail(message);
    }

    return true;
}

QVariantList OpenWith::otherApps(const QString &mime)
{
    QSet<QString> seen;
    for (const QVariant &value : appsForMime(mime))
        seen.insert(value.toMap().value(QStringLiteral("id")).toString());

    const AppList all(g_app_info_get_all());
    QList<QVariantMap> entries;
    appendApps(all.get(), seen, entries);

    std::sort(entries.begin(), entries.end(), [](const QVariantMap &a, const QVariantMap &b) {
        return a.value(QStringLiteral("name")).toString().compare(
                   b.value(QStringLiteral("name")).toString(), Qt::CaseInsensitive)
            < 0;
    });

    QVariantList result;
    for (const QVariantMap &entry : entries) {
        QVariantMap item = entry;
        item.insert(QStringLiteral("isDefault"), false);
        result.append(item);
    }
    return result;
}

bool OpenWith::launch(const QString &appId, const QString &, const QList<QUrl> &urls,
                      QString *error)
{
    const auto fail = [error](const QString &message) {
        if (error)
            *error = message;
        return false;
    };

    if (appId.isEmpty() || urls.isEmpty())
        return fail(QCoreApplication::translate("Ooze", "No hay aplicación o archivos que abrir"));

    const AppList all(g_app_info_get_all());
    GAppInfo *target = findApp(all, appId);

    if (!target)
        return fail(QCoreApplication::translate("Ooze", "La aplicación ya no está disponible"));

    QList<QByteArray> encoded;
    encoded.reserve(urls.size());
    GList *uris = nullptr;
    for (const QUrl &url : urls) {
        encoded.append(url.toEncoded());
        uris = g_list_append(uris, const_cast<char *>(encoded.last().constData()));
    }

    GError *gerror = nullptr;
    const gboolean ok = g_app_info_launch_uris(target, uris, nullptr, &gerror);
    g_list_free(uris);

    if (!ok) {
        const QString message = gerror ? QString::fromUtf8(gerror->message)
                                       : QCoreApplication::translate("Ooze", "No se pudo lanzar la aplicación");
        if (gerror)
            g_error_free(gerror);
        return fail(message);
    }

    return true;
}
