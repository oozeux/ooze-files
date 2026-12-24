#include "app/ApplicationController.h"

#include "app/I18n.h"
#include "app/TabController.h"
#include "app/TabListModel.h"
#include "core/Archive.h"
#include "core/ArchiveOpener.h"
#include "core/ArchiveReader.h"
#include "core/Devices.h"
#include "core/NetworkLocations.h"
#include "core/DirectoryLoader.h"
#include "core/FileListModel.h"
#include "core/FileListProxyModel.h"
#include "core/FileOperations.h"
#include "core/FilePermissions.h"
#include "core/FilePreview.h"
#include "core/FolderSize.h"
#include "core/Executable.h"
#include "core/OpenWith.h"
#include "core/PathUtils.h"
#include "core/Places.h"
#include "core/SelectionSummary.h"
#include "core/TrashService.h"
#include "core/TerminalLauncher.h"
#include "settings/Config.h"
#include "theme/PortalSettings.h"
#include "theme/ThemeStore.h"
#include "vfs/VfsRegistry.h"

#include <algorithm>
#include <utility>
#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QFont>
#include <QImage>
#include <QGuiApplication>
#include <QLocale>
#include <QMimeData>
#include <QMimeDatabase>
#include <QStyleHints>
#include <QRunnable>
#include <QThreadPool>

#include <QLoggingCategory>
#include <QCoreApplication>
#include <QProcess>

Q_LOGGING_CATEGORY(lcApp, "ooze.files.app")

namespace {
QString countTextHelper(int count)
{
    return count == 1 ? QCoreApplication::translate("Ooze", "1 elemento") : QCoreApplication::translate("Ooze", "%1 elementos").arg(count);
}

QString mimeForIndex(const QModelIndex &index)
{
    const QString known = index.data(FileListModel::MimeRole).toString();
    if (!known.isEmpty())
        return known;

    const QUrl url(index.data(FileListModel::UrlRole).toString());
    return url.isLocalFile() ? QMimeDatabase().mimeTypeForFile(url.toLocalFile()).name()
                             : QString();
}
}

ApplicationController::ApplicationController(Config *config, QObject *parent)
    : QObject(parent)
    , m_config(config)
    , m_registry(new VfsRegistry(this))
    , m_loader(new DirectoryLoader(m_registry, this))
    , m_tabModel(new TabListModel(this))
    , m_operations(new FileOperations(this))
    , m_archiveOpener(new ArchiveOpener(this))
    , m_terminal(new TerminalLauncher(this))
    , m_theme(new ThemeStore(this))
    , m_portal(new PortalSettings(this))
    , m_folderSize(new FolderSizeService(this))
    , m_places(Places::build(config->customPlaces(), config->placesOrder()))
{
    m_activeTab = createTab();
    m_tabs.append(m_activeTab);
    m_activeIndex = 0;
    m_activeTab->activate();
    rebuildTabModel();

    connect(m_folderSize, &FolderSizeService::progress, this, &ApplicationController::folderSizeProgress);
    connect(m_folderSize, &FolderSizeService::finished, this, &ApplicationController::folderSizeFinished);

    connect(m_archiveOpener, &ArchiveOpener::started, this, [this](const QString &name) {
        setStatus(tr("Extrayendo «%1»…").arg(name));
    });
    connect(m_archiveOpener, &ArchiveOpener::ready, this, [this](const QString &path) {
        setStatus({});
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
            setStatus(QCoreApplication::translate("Ooze", "No hay ninguna aplicación para abrir este archivo"));
    });
    connect(m_archiveOpener, &ArchiveOpener::failed, this, [this](const QString &message) {
        setStatus(message);
        emit errorOccurred(message);
    });
    connect(m_archiveOpener, &ArchiveOpener::passphraseRequired, this, [this](const QUrl &member) {
        QByteArray archivePath;
        if (!PathUtils::parseArchiveUrl(member, &archivePath, nullptr))
            return;
        m_pendingOpen = member;
        m_pendingExtract = QUrl();
        m_pendingMembers.clear();
        setStatus(tr("Contraseña necesaria"));
        emit archivePassphraseRequested(PathUtils::displayName(archivePath.mid(archivePath.lastIndexOf('/') + 1)));
    });
    connect(m_operations, &FileOperations::archivePassphraseRequested, this, [this](const QString &path) {
        m_pendingOpen = QUrl();
        m_pendingExtract = QUrl();
        emit archivePassphraseRequested(QFileInfo(path).fileName());
    });
    connect(m_operations, &FileOperations::extractPassphraseRequested, this,
            [this](const QString &path, bool rejected) {
                m_pendingOpen = QUrl();
                m_pendingMembers.clear();
                m_pendingExtract = QUrl::fromLocalFile(path);
                emit archivePassphraseRequested(QFileInfo(path).fileName(), rejected);
            });
    connect(m_config, &Config::openArchivesInsideChanged,
            this, &ApplicationController::openArchivesInsideChanged);
    QThreadPool::globalInstance()->start(QRunnable::create([] { ArchiveOpener::cleanStale(); }));

    connect(m_operations, &FileOperations::conflictRequested, this, [this](const QVariantMap &info) {
        QVariantMap details = info;
        const auto sizeText = [](qint64 bytes) {
            return bytes < 0 ? QString() : PathUtils::formatSize(bytes);
        };
        const auto dateText = [](qint64 milliseconds) {
            return QLocale().toString(QDateTime::fromMSecsSinceEpoch(milliseconds), QLocale::ShortFormat);
        };
        details.insert(QStringLiteral("sourceSizeText"), sizeText(info.value(QStringLiteral("sourceSize")).toLongLong()));
        details.insert(QStringLiteral("targetSizeText"), sizeText(info.value(QStringLiteral("targetSize")).toLongLong()));
        details.insert(QStringLiteral("sourceModifiedText"), dateText(info.value(QStringLiteral("sourceModified")).toLongLong()));
        details.insert(QStringLiteral("targetModifiedText"), dateText(info.value(QStringLiteral("targetModified")).toLongLong()));
        emit conflictRequested(details);
    });
    const auto setOperationPercent = [this](int percent) {
        if (m_operationPercent == percent)
            return;
        m_operationPercent = percent;
        emit operationPercentChanged();
    };
    const auto setOperationDetails = [this](const QString &title, const QString &item,
                                            qlonglong done, qlonglong total) {
        if (m_operationTitle == title && m_operationItem == item && m_operationDone == done
            && m_operationTotal == total)
            return;
        m_operationTitle = title;
        m_operationItem = item;
        m_operationDone = done;
        m_operationTotal = total;
        emit operationDetailsChanged();
    };
    connect(m_operations, &FileOperations::operationStarted, this,
            [this, setOperationPercent, setOperationDetails](const QString &description) {
                setOperationPercent(-1);
                m_operationCounting = false;
                QString title = description;
                if (title.endsWith(QChar(0x2026)))
                    title.chop(1);
                setOperationDetails(title, QString(), 0, 0);
                if (m_operationTab.isNull())
                    m_operationTab = m_activeTab;
                setStatus(description);
            });
    connect(m_operations, &FileOperations::operationProgress, this,
            [this, setOperationDetails](const QString &description) {
                setStatus(description);
                setOperationDetails(m_operationTitle, description, m_operationDone, m_operationTotal);
            });
    connect(m_operations, &FileOperations::operationPercent, this, setOperationPercent);
    connect(m_operations, &FileOperations::operationBytes, this,
            [this, setOperationDetails](qint64 done, qint64 total) {
                m_operationCounting = false;
                setOperationDetails(m_operationTitle, m_operationItem, done, total);
            });
    connect(m_operations, &FileOperations::operationItems, this,
            [this, setOperationDetails](qint64 done, qint64 total) {
                m_operationCounting = true;
                setOperationDetails(m_operationTitle, m_operationItem, done, total);
            });
    connect(m_operations, &FileOperations::operationFinished, this,
            [this, setOperationPercent, setOperationDetails](int action, bool success,
                                                             const QString &message,
                                                             const QString &createdName,
                                                             bool createdIsDirectory) {
                setOperationPercent(-1);
                setOperationDetails(QString(), QString(), 0, 0);
                setStatus(message);

                QPointer<TabController> origin = m_operationTab;
                m_operationTab.clear();

                if (!success) {
                    m_pendingCutPaste = false;
                    emit errorOccurred(message);
                    if (origin)
                        origin->refreshAfterOperation();
                    else if (m_activeTab)
                        m_activeTab->refresh();
                    markOtherTabsDirty(origin);
                    return;
                }

                if (action == FileOperations::Move && m_pendingCutPaste)
                    clearCutClipboard();
                m_pendingCutPaste = false;

                if (!createdName.isEmpty()) {
                    TabController *target = origin ? origin.data() : m_activeTab;
                    if (target)
                        target->setPendingSelection(createdName);
                }

                if (origin)
                    origin->refreshAfterOperation();
                else if (m_activeTab)
                    m_activeTab->refresh();
                markOtherTabsDirty(origin);

                Q_UNUSED(createdIsDirectory)
            });

    m_deviceMonitor = new DeviceMonitor(this);
    connect(m_deviceMonitor, &DeviceMonitor::devicesChanged, this,
            &ApplicationController::devicesChanged);
    connect(m_deviceMonitor, &DeviceMonitor::mounted, this,
            [this](const QString &objectPath, const QString &mountPoint) {
                setStatus(tr("Montado en %1").arg(mountPoint));
                if (m_pendingDeviceOpen == objectPath) {
                    m_pendingDeviceOpen.clear();
                    goToUrl(QUrl::fromLocalFile(mountPoint));
                }
            });
    connect(m_deviceMonitor, &DeviceMonitor::finished, this,
            [this](const QString &message) { setStatus(message); });
    connect(m_deviceMonitor, &DeviceMonitor::errorOccurred, this,
            [this](const QString &message) {
                m_pendingDeviceOpen.clear();
                setStatus(message);
                emit errorOccurred(message);
            });
    m_deviceMonitor->start();

    if (m_config->networkEnabled()) {
        m_network = new NetworkService(Network::gvfsRoot(), this);
        connect(m_network, &NetworkService::mountsChanged, this,
                &ApplicationController::networkChanged);
        m_networkSecrets = new NetworkSecrets(this);
        connect(m_network, &NetworkService::discoveringChanged, this,
                &ApplicationController::networkDiscoveryChanged);
        connect(m_network, &NetworkService::discoveryFinished, this,
                [this](const QVector<Network::DiscoveredServer> &servers, const QString &error) {
                    QVariantList list;
                    for (const Network::DiscoveredServer &server : servers) {
                        QVariantMap item;
                        item.insert(QStringLiteral("name"), server.name);
                        item.insert(QStringLiteral("url"), server.url);
                        item.insert(QStringLiteral("scheme"), server.scheme.toUpper());
                        item.insert(QStringLiteral("host"), server.host);
                        list.append(item);
                    }
                    m_networkDiscovered = list;
                    m_networkDiscoveryError = error;
                    emit networkDiscoveryChanged();
                });
        connect(m_network, &NetworkService::mounted, this,
                [this](const QString &url, const QString &path) {
                    setStatus(tr("Conectado a «%1»").arg(Network::defaultName(url)));
                    finishNetworkLogin(url, true);
                    if (m_pendingNetwork == url) {
                        m_pendingNetwork.clear();
                        goToUrl(QUrl::fromLocalFile(path + Network::subPathOf(url)));
                    }
                });
        connect(m_network, &NetworkService::finished, this,
                [this](const QString &message) { setStatus(message); });
        connect(m_network, &NetworkService::errorOccurred, this,
                [this](const QString &url, const QString &message, bool needsCredentials) {
                    finishNetworkLogin(url, false);
                    if (m_pendingNetwork == url)
                        m_pendingNetwork.clear();
                    setStatus(message);
                    if (needsCredentials)
                        emit networkCredentialsNeeded(url);
                    else
                        emit errorOccurred(message);
                });
        m_network->start();
    }
    connect(m_config, &Config::networkLocationsChanged, this, &ApplicationController::networkChanged);
    connect(m_config, &Config::networkEnabledChanged, this, &ApplicationController::networkSettingChanged);

    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        connect(clipboard, &QClipboard::dataChanged, this, &ApplicationController::syncClipboard);
        syncClipboard();
    }

    connect(m_config, &Config::customPlacesChanged, this, &ApplicationController::rebuildPlaces);
    connect(m_config, &Config::placesOrderChanged, this, &ApplicationController::rebuildPlaces);

    connect(m_operations, &FileOperations::changeRecorded, this,
            [this](int kind, const QString &label, const QStringList &firsts,
                   const QStringList &seconds) {
                JournalEntry entry;
                entry.kind = static_cast<JournalEntry::Kind>(kind);
                entry.label = label;
                entry.firsts = firsts;
                entry.seconds = seconds;
                m_undo.push(entry);
                emit undoStateChanged();
            });
    connect(m_operations, &FileOperations::journalApplied, this,
            [this](bool undo, bool success, const QString &, const QStringList &firsts,
                   const QStringList &seconds) {
                m_undoBusy = false;
                if (success) {
                    JournalEntry entry = undo ? m_undo.nextUndo() : m_undo.nextRedo();
                    entry.firsts = firsts;
                    entry.seconds = seconds;
                    if (undo)
                        m_undo.commitUndo(entry);
                    else
                        m_undo.commitRedo(entry);
                }
                emit undoStateChanged();

                if (success)
                    refreshOperationTab();
            });

    connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, this,
            &ApplicationController::clipboardChanged);

    connect(m_config, &Config::themeModeChanged,
            this, &ApplicationController::themeModeChanged);
    connect(m_config, &Config::activeStyleChanged, this, &ApplicationController::activeStyleChanged);
    connect(m_config, &Config::collapsedSectionsChanged, this, &ApplicationController::collapsedSectionsChanged);
    connect(m_config, &Config::densityChanged,
            this, &ApplicationController::densityChanged);
    connect(m_config, &Config::glassChanged,
            this, &ApplicationController::glassChanged);
    connect(m_config, &Config::glassOpacityChanged,
            this, &ApplicationController::glassOpacityChanged);
    connect(m_config, &Config::gridStyleChanged,
            this, &ApplicationController::gridStyleChanged);
    connect(m_config, &Config::languageChanged, this, [this] {
        I18n::apply(m_config->language());
        rebuildPlaces();
        emit languageChanged();
    });
    connect(m_config, &Config::iconSizeChanged,
            this, &ApplicationController::iconSizeChanged);
    connect(m_config, &Config::showHiddenChanged, this, [this] {
        for (TabController *tab : m_tabs)
            tab->setShowHidden(m_config->showHidden());
        if (m_splitTab) {
            m_splitTab->setShowHidden(m_config->showHidden());
            m_splitTab->clearSelection();
        }
        if (m_activeTab)
            m_activeTab->clearSelection();
        emit showHiddenChanged();
    });
    connect(m_config, &Config::singleClickOpenChanged,
            this, &ApplicationController::singleClickOpenChanged);
    connect(m_config, &Config::thumbnailsChanged,
            this, &ApplicationController::thumbnailsChanged);
    connect(m_config, &Config::infoPanelChanged,
            this, &ApplicationController::infoPanelChanged);
    connect(m_config, &Config::sortModeChanged, this, [this] {
        for (TabController *tab : m_tabs)
            tab->setSortMode(m_config->sortMode());
        if (m_splitTab)
            m_splitTab->setSortMode(m_config->sortMode());
        emit sortModeChanged();
    });
    connect(m_config, &Config::sortDescendingChanged, this, [this] {
        for (TabController *tab : m_tabs)
            tab->setSortDescending(m_config->sortDescending());
        if (m_splitTab)
            m_splitTab->setSortDescending(m_config->sortDescending());
        emit sortDescendingChanged();
    });
    connect(m_config, &Config::viewModeChanged,
            this, &ApplicationController::viewModeChanged);
    connect(m_config, &Config::restoreSessionChanged,
            this, &ApplicationController::restoreSessionChanged);
    connect(m_config, &Config::singleInstanceChanged,
            this, &ApplicationController::singleInstanceChanged);
    connect(m_config, &Config::alwaysShowTabBarChanged,
            this, &ApplicationController::alwaysShowTabBarChanged);
    connect(m_config, &Config::lightweightChanged,
            this, &ApplicationController::lightweightChanged);
    connect(m_config, &Config::terminalCommandChanged,
            this, &ApplicationController::terminalCommandChanged);
    connect(m_config, &Config::errorOccurred, this, &ApplicationController::errorOccurred);

    if (QStyleHints *hints = QGuiApplication::styleHints()) {
        m_systemDark = hints->colorScheme() == Qt::ColorScheme::Dark;
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this](Qt::ColorScheme scheme) {
            const bool dark = scheme == Qt::ColorScheme::Dark;
            if (dark == m_systemDark)
                return;
            m_systemDark = dark;
            emit systemDarkChanged();
            emit effectiveDarkChanged();
            bumpIconRevision();
        });
    }

    connect(m_portal, &PortalSettings::accentChanged, this, [this](const QColor &accent) {
        m_theme->setSystemAccent(accent);
    });
    connect(m_portal, &PortalSettings::colorSchemeChanged, this, [this](int scheme) {
        const QStyleHints *hints = QGuiApplication::styleHints();
        if (!hints || hints->colorScheme() != Qt::ColorScheme::Unknown)
            return;
        if (scheme != 1 && scheme != 2)
            return;

        const bool dark = scheme == 1;
        if (dark == m_systemDark)
            return;

        m_systemDark = dark;
        emit systemDarkChanged();
        emit effectiveDarkChanged();
        bumpIconRevision();
    });

    m_theme->apply(m_config->paletteId(), effectiveDark());

    connect(m_config, &Config::paletteIdChanged, this, [this] {
        m_theme->apply(m_config->paletteId(), effectiveDark());
        emit paletteIdChanged();
    });
    connect(m_config, &Config::iconThemeChanged, this, [this] {
        emit iconThemeChanged();
        bumpIconRevision();
    });
    connect(m_config, &Config::fontScaleChanged, this, &ApplicationController::uiFontScaleChanged);
    connect(m_config, &Config::fontSizeChanged,
            this, &ApplicationController::fontSizeSettingChanged);
    connect(m_config, &Config::fontFamilyChanged, this,
            &ApplicationController::uiFontFamilyChanged);
    connect(this, &ApplicationController::effectiveDarkChanged, this, [this] {
        m_theme->apply(m_config->paletteId(), effectiveDark());
    });
    connect(m_theme, &ThemeStore::lastErrorChanged, this, [this] {
        if (!m_theme->lastError().isEmpty())
            setStatus(m_theme->lastError());
    });
}

ApplicationController::~ApplicationController()
{
    // DirectoryLoader worker tasks hold backend pointers owned by the
    // registry. Destroying the loader first cancels and joins those tasks
    // while the registry is still alive.
    delete m_splitLoader;
    m_splitLoader = nullptr;
    delete m_loader;
    m_loader = nullptr;
}

TabController *ApplicationController::createTab(const QUrl &url, const QString &selectName)
{
    auto *tab = new TabController(m_loader, this);
    applyProxySettings(tab);
    connectTab(tab);

    if (url.isValid())
        tab->start(url, selectName);
    else if (!selectName.isEmpty())
        tab->setPendingSelection(selectName);

    return tab;
}

void ApplicationController::connectTab(TabController *tab)
{
    connect(tab, &TabController::currentUrlChanged, this, [this, tab] {
        const int index = indexOfTab(tab);
        if (index >= 0)
            syncTabEntry(index);

        if (tab != m_activeTab)
            return;

        m_config->setLastPath(tab->currentUrl().toString());
        emit currentUrlChanged();
        saveSession();
    });

    connect(tab, &TabController::titleChanged, this, [this, tab] {
        const int index = indexOfTab(tab);
        if (index >= 0)
            syncTabEntry(index);
    });

    connect(tab, &TabController::historyChanged, this, [this, tab] {
        if (tab == m_activeTab)
            emit historyChanged();
    });
    connect(tab, &TabController::itemCountChanged, this, [this, tab] {
        if (tab == m_activeTab)
            emit itemCountChanged();
    });
    connect(tab, &TabController::selectionChanged, this, [this, tab] {
        if (tab == m_activeTab)
            emit selectionChanged();
    });
    connect(tab, &TabController::statusMessageChanged, this, [this, tab] {
        if (tab == m_activeTab)
            emit statusMessageChanged();
    });
    connect(tab, &TabController::pendingSelectionChanged, this, [this, tab] {
        if (tab == m_activeTab)
            emit pendingSelectionChanged();
    });
    connect(tab, &TabController::filterTextChanged, this, [this, tab] {
        if (tab == m_activeTab)
            emit filterTextChanged();
    });
    connect(tab, &TabController::loadingChanged, this, [this, tab] {
        if (tab == m_activeTab)
            emit loadingChanged();
    });
    connect(tab, &TabController::selectRowRequested, this, [this, tab](int row) {
        if (tab == m_activeTab)
            emit selectRowRequested(row);
    });
}

QObject *ApplicationController::primaryPane() const
{
    return primaryTab();
}

QObject *ApplicationController::splitPane() const
{
    return m_splitTab;
}

int ApplicationController::focusedPane() const
{
    return m_splitTab && m_activeTab == m_splitTab ? 1 : 0;
}

TabController *ApplicationController::primaryTab() const
{
    return m_activeIndex >= 0 && m_activeIndex < m_tabs.size() ? m_tabs.at(m_activeIndex) : nullptr;
}

TabController *ApplicationController::otherTab() const
{
    if (!m_splitTab)
        return nullptr;
    return m_activeTab == m_splitTab ? primaryTab() : m_splitTab;
}

void ApplicationController::setFocusedTab(TabController *tab)
{
    if (!tab || tab == m_activeTab)
        return;

    m_activeTab = tab;

    emit filesChanged();
    emit currentUrlChanged();
    emit historyChanged();
    emit itemCountChanged();
    emit loadingChanged();
    emit statusMessageChanged();
    emit pendingSelectionChanged();
    emit selectionChanged();
    emit filterTextChanged();
    emit focusedPaneChanged();

    m_config->setLastPath(m_activeTab->currentUrl().toString());
}

void ApplicationController::restorePrimaryFocus()
{
    if (m_splitTab && m_activeTab == m_splitTab)
        setFocusedTab(primaryTab());
}

void ApplicationController::toggleSplit()
{
    if (m_splitTab)
        closeSplit();
    else
        openSplit();
}

void ApplicationController::openSplit(const QUrl &url)
{
    if (m_splitTab || !m_activeTab)
        return;

    QUrl target = url;
    if (!target.isValid() && m_activeTab)
        target = m_activeTab->currentUrl();
    if (!target.isValid())
        target = QUrl::fromLocalFile(QDir::homePath());

    m_splitLoader = new DirectoryLoader(m_registry, this);
    m_splitTab = new TabController(m_splitLoader, this);
    applyProxySettings(m_splitTab);
    connectTab(m_splitTab);
    m_splitTab->activate();
    m_splitTab->start(target);

    emit splitChanged();
    emit focusedPaneChanged();
}

void ApplicationController::closeSplit()
{
    if (!m_splitTab)
        return;

    if (m_activeTab == m_splitTab)
        setFocusedTab(primaryTab());

    TabController *tab = m_splitTab;
    DirectoryLoader *loader = m_splitLoader;
    m_splitTab = nullptr;
    m_splitLoader = nullptr;

    emit splitChanged();
    emit focusedPaneChanged();

    tab->deactivate();
    tab->disconnect(this);
    tab->deleteLater();
    loader->deleteLater();
}

void ApplicationController::focusPane(int pane)
{
    if (!m_splitTab)
        return;
    setFocusedTab(pane == 1 ? m_splitTab : primaryTab());
}

void ApplicationController::focusOtherPane()
{
    if (!m_splitTab)
        return;
    setFocusedTab(otherTab());
}

void ApplicationController::copyToOtherPane()
{
    transferToOtherPane(false);
}

void ApplicationController::moveToOtherPane()
{
    transferToOtherPane(true);
}

void ApplicationController::mirrorToOtherPane()
{
    TabController *other = otherTab();
    if (!other || !m_activeTab)
        return;
    other->navigate(m_activeTab->currentUrl(), true);
}

void ApplicationController::transferToOtherPane(bool move)
{
    TabController *other = otherTab();
    if (!other || !m_activeTab)
        return;

    const QUrl target = other->currentUrl();
    if (!target.isLocalFile()) {
        setStatus(QCoreApplication::translate("Ooze", "No se puede soltar en esta ubicación"));
        return;
    }

    if (m_activeTab->currentUrl() == target) {
        setStatus(QCoreApplication::translate("Ooze", "Los dos paneles muestran la misma carpeta"));
        return;
    }

    const QVector<QUrl> sources = m_activeTab->selectedUrlsInOrder();
    if (sources.isEmpty())
        return;

    if (m_operationTab.isNull())
        m_operationTab = m_activeTab;

    if (move) {
        m_operations->move(sources, target);
        setStatus(QCoreApplication::translate("Ooze", "Moviendo…"));
    } else {
        m_operations->copy(sources, target);
        setStatus(QCoreApplication::translate("Ooze", "Copiando…"));
    }
}

void ApplicationController::insertTab(TabController *tab, int index)
{
    index = qBound(0, index, int(m_tabs.size()));
    m_tabs.insert(index, tab);

    if (m_activeTab && index <= m_activeIndex)
        ++m_activeIndex;

    rebuildTabModel();
    emit tabsChanged();
    saveSession();
}

void ApplicationController::removeTabAt(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    restorePrimaryFocus();

    TabController *tab = m_tabs.takeAt(index);

    if (tab == m_activeTab) {
        m_activeTab = nullptr;
        m_activeIndex = qMin(index, int(m_tabs.size()) - 1);
        if (m_activeIndex >= 0) {
            m_activeTab = m_tabs.at(m_activeIndex);
            m_activeTab->activate();
        }
    } else if (index < m_activeIndex) {
        --m_activeIndex;
    }

    tab->deleteLater();
    rebuildTabModel();
    emit tabsChanged();
    emit primaryPaneChanged();
    saveSession();
}

void ApplicationController::activateTabInternal(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;
    if (index == m_activeIndex) {
        restorePrimaryFocus();
        return;
    }

    restorePrimaryFocus();

    TabController *old = m_activeTab;
    m_activeTab = nullptr;
    if (old)
        old->deactivate();

    m_activeIndex = index;
    m_activeTab = m_tabs.at(index);
    m_activeTab->activate();
    m_tabModel->setActive(index);

    emit filesChanged();
    emit currentUrlChanged();
    emit historyChanged();
    emit itemCountChanged();
    emit loadingChanged();
    emit statusMessageChanged();
    emit pendingSelectionChanged();
    emit selectionChanged();
    emit filterTextChanged();
    emit primaryPaneChanged();
    emit activeTabChanged();

    m_config->setLastPath(m_activeTab->currentUrl().toString());
    saveSession();
}

void ApplicationController::rebuildTabModel()
{
    QVector<TabListModel::Entry> entries;
    entries.reserve(m_tabs.size());

    for (int index = 0; index < m_tabs.size(); ++index) {
        TabController *tab = m_tabs.at(index);
        TabListModel::Entry entry;
        entry.title = tab->title();
        entry.url = tab->currentUrl();
        entry.active = index == m_activeIndex;
        entries.append(entry);
    }

    m_tabModel->setEntries(entries);
}

void ApplicationController::syncTabEntry(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    TabController *tab = m_tabs.at(index);
    m_tabModel->updateEntry(index, tab->title(), tab->currentUrl());
}

int ApplicationController::indexOfTab(const TabController *tab) const
{
    for (int index = 0; index < m_tabs.size(); ++index) {
        if (m_tabs.at(index) == tab)
            return index;
    }
    return -1;
}

void ApplicationController::markOtherTabsDirty(const TabController *except)
{
    for (TabController *tab : m_tabs) {
        if (tab == except)
            continue;
        if (tab->isActive())
            tab->refreshAfterOperation();
        else
            tab->markDirty();
    }

    if (m_splitTab && m_splitTab != except)
        m_splitTab->refreshAfterOperation();
}

void ApplicationController::refreshOperationTab()
{
    QPointer<TabController> origin = m_operationTab;
    m_operationTab.clear();

    if (origin)
        origin->refreshAfterOperation();
    else if (m_activeTab)
        m_activeTab->refresh();

    markOtherTabsDirty(origin);
}

void ApplicationController::applyProxySettings(TabController *tab)
{
    tab->setShowHidden(m_config->showHidden());
    tab->setSortMode(m_config->sortMode());
    tab->setSortDescending(m_config->sortDescending());
}

void ApplicationController::start(const QUrl &url, const QString &selectName,
                                  bool explicitTarget)
{
    if (!m_activeTab)
        return;

    if (!explicitTarget && m_config->restoreSession()) {
        QVector<QUrl> restored;
        const int limit = m_config->maxTabs();
        const int storedActive = m_config->sessionActiveTab();

        for (const QVariant &value : m_config->sessionTabs()) {
            if (restored.size() >= limit)
                break;

            const QUrl candidate(value.toString());
            if (!candidate.isValid() || !candidate.isLocalFile())
                continue;
            if (!QFileInfo(candidate.toLocalFile()).isDir())
                continue;

            restored.append(candidate);
        }

        if (!restored.isEmpty()) {
            m_activeTab->start(restored.constFirst());

            for (int index = 1; index < restored.size(); ++index) {
                TabController *tab = createTab(restored.at(index));
                insertTab(tab, int(m_tabs.size()));
            }

            const int active = qBound(0, storedActive, int(restored.size()) - 1);
            if (active > 0)
                activateTabInternal(active);

            saveSession();
            return;
        }
    }

    m_activeTab->start(url, selectName);
}

void ApplicationController::saveSession()
{
    if (!m_config)
        return;

    QVariantList urls;
    urls.reserve(m_tabs.size());
    for (const TabController *tab : std::as_const(m_tabs))
        urls.append(tab->currentUrl().toString());

    m_config->setSession(urls, m_activeIndex);
}

void ApplicationController::flushSession()
{
    saveSession();
    if (m_config)
        m_config->save();
}

QAbstractItemModel *ApplicationController::files() const
{
    return m_activeTab ? m_activeTab->proxy() : nullptr;
}

QAbstractItemModel *ApplicationController::tabs() const
{
    return m_tabModel;
}

bool ApplicationController::singleInstance() const
{
    return m_config->singleInstance();
}

void ApplicationController::setSingleInstance(bool enabled)
{
    m_config->setSingleInstance(enabled);
}

bool ApplicationController::openNewWindow()
{
    return openUrlInNewWindow(currentUrl().toString());
}

bool ApplicationController::openUrlInNewWindow(const QString &target)
{
    QStringList arguments{QStringLiteral("--new-window")};

    const QUrl url(target);
    if (url.isLocalFile())
        arguments << QStringLiteral("--") << url.toLocalFile();
    else if (url.isValid() && !url.scheme().isEmpty())
        arguments << QStringLiteral("--") << url.toString();

    if (!QProcess::startDetached(QCoreApplication::applicationFilePath(), arguments)) {
        setStatus(tr("No se pudo abrir una ventana nueva"));
        return false;
    }
    return true;
}

bool ApplicationController::restoreSession() const
{
    return m_config->restoreSession();
}

void ApplicationController::setRestoreSession(bool enabled)
{
    m_config->setRestoreSession(enabled);
}

bool ApplicationController::alwaysShowTabBar() const
{
    return m_config->alwaysShowTabBar();
}

void ApplicationController::setAlwaysShowTabBar(bool enabled)
{
    m_config->setAlwaysShowTabBar(enabled);
}

QUrl ApplicationController::currentUrl() const
{
    return m_activeTab ? m_activeTab->currentUrl() : QUrl();
}

QString ApplicationController::currentPath() const
{
    return m_activeTab ? m_activeTab->currentPath() : QString();
}

QVariantList ApplicationController::breadcrumb() const
{
    return m_activeTab ? m_activeTab->breadcrumb() : QVariantList();
}

QVariantList ApplicationController::places() const
{
    return m_places;
}

QVariantList ApplicationController::devices() const
{
    return m_deviceMonitor ? m_deviceMonitor->devices() : QVariantList();
}

bool ApplicationController::canGoBack() const
{
    return m_activeTab && m_activeTab->canGoBack();
}

bool ApplicationController::canGoForward() const
{
    return m_activeTab && m_activeTab->canGoForward();
}

int ApplicationController::itemCount() const
{
    return m_activeTab ? m_activeTab->itemCount() : 0;
}

QString ApplicationController::freeSpaceText() const
{
    return m_activeTab ? m_activeTab->freeSpaceText() : QString();
}

qreal ApplicationController::usedSpaceFraction() const
{
    return m_activeTab ? m_activeTab->usedSpaceFraction() : -1;
}

bool ApplicationController::loading() const
{
    return m_activeTab && m_activeTab->loading();
}

QString ApplicationController::statusMessage() const
{
    return m_activeTab ? m_activeTab->statusMessage() : QString();
}

QString ApplicationController::pendingSelection() const
{
    return m_activeTab ? m_activeTab->pendingSelection() : QString();
}

int ApplicationController::selectionCount() const
{
    return m_activeTab ? m_activeTab->selectionCount() : 0;
}

int ApplicationController::selectionRevision() const
{
    return m_activeTab ? m_activeTab->selectionRevision() : 0;
}

bool ApplicationController::canRenameSelection() const
{
    return m_activeTab && m_activeTab->canRenameSelection();
}

bool ApplicationController::selectedIsDirectory() const
{
    return m_activeTab && m_activeTab->selectedIsDirectory();
}

QString ApplicationController::selectedName() const
{
    return m_activeTab ? m_activeTab->selectedName() : QString();
}

bool ApplicationController::inVirtualLocation() const
{
    if (!m_activeTab)
        return false;
    const QUrl url = m_activeTab->currentUrl();
    return url.isValid() && !url.isLocalFile();
}

bool ApplicationController::inTrash() const
{
    return m_activeTab && m_activeTab->currentUrl().scheme() == QLatin1String("trash");
}

QString ApplicationController::virtualKind() const
{
    if (!m_activeTab)
        return {};
    const QString scheme = m_activeTab->currentUrl().scheme();
    return PathUtils::isVirtual(m_activeTab->currentUrl()) ? scheme : QString();
}

bool ApplicationController::infoColumns() const
{
    if (!m_activeTab)
        return false;
    const QUrl url = m_activeTab->currentUrl();
    if (url.scheme() == QLatin1String("recent"))
        return true;
    return url.scheme() == QLatin1String("trash")
        && (url.path().isEmpty() || url.path() == QLatin1String("/"));
}

void ApplicationController::restoreSelection()
{
    if (!m_activeTab || !inTrash())
        return;

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.isEmpty())
        return;

    m_operations->restoreTrashItems(urls);
    setStatus(QCoreApplication::translate("Ooze", "Restaurando…"));
}

void ApplicationController::requestTrashDeletion()
{
    if (!m_activeTab)
        return;

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.isEmpty())
        return;

    m_pendingTrashDelete = urls;
    const QString message = urls.size() == 1
        ? QCoreApplication::translate("Ooze", "El elemento se eliminará de forma permanente y no se podrá recuperar.")
        : QCoreApplication::translate("Ooze", "Los %1 elementos se eliminarán de forma permanente y no se podrán recuperar.")
              .arg(urls.size());
    emit confirmationRequested(QStringLiteral("trashDelete"),
                               QCoreApplication::translate("Ooze", "¿Eliminar permanentemente?"), message,
                               QCoreApplication::translate("Ooze", "Eliminar"));
}

bool ApplicationController::trashHasItems() const
{
    return TrashService::hasItems();
}

void ApplicationController::restoreAllTrash()
{
    QVector<QUrl> urls;
    for (const TrashItem &item : TrashService::allItems())
        urls.append(TrashService::virtualUrlForPath(item.path));
    if (urls.isEmpty())
        return;

    m_operations->restoreTrashItems(urls);
    setStatus(QCoreApplication::translate("Ooze", "Restaurando…"));
}

void ApplicationController::emptyTrash()
{
    if (!TrashService::hasItems()) {
        setStatus(QCoreApplication::translate("Ooze", "La papelera está vacía"));
        return;
    }

    emit confirmationRequested(QStringLiteral("trashEmpty"),
                               QCoreApplication::translate("Ooze", "¿Vaciar la papelera?"),
                               QCoreApplication::translate("Ooze", "Todos los elementos se eliminarán de forma permanente y no se podrán recuperar."),
                               QCoreApplication::translate("Ooze", "Vaciar"));
}

void ApplicationController::confirmAction(const QString &id)
{
    if (id == QLatin1String("trashDelete")) {
        const QVector<QUrl> urls = std::exchange(m_pendingTrashDelete, {});
        if (urls.isEmpty())
            return;
        m_operations->deleteTrashItems(urls);
        setStatus(QCoreApplication::translate("Ooze", "Eliminando…"));
    } else if (id == QLatin1String("trashEmpty")) {
        m_operations->emptyTrash();
        setStatus(QCoreApplication::translate("Ooze", "Vaciando la papelera…"));
    }
}

void ApplicationController::trashUrls(const QList<QUrl> &urls)
{
    QVector<QUrl> local;
    for (const QUrl &url : urls) {
        if (url.isLocalFile())
            local.append(url);
    }

    if (local.isEmpty()) {
        setStatus(QCoreApplication::translate("Ooze", "Solo se admiten archivos locales"));
        return;
    }

    m_operations->trash(local);
    setStatus(QCoreApplication::translate("Ooze", "Enviando a la papelera…"));
}

bool ApplicationController::inArchive() const
{
    return m_activeTab && PathUtils::isArchive(m_activeTab->currentUrl());
}

bool ApplicationController::openArchivesInside() const
{
    return m_config->openArchivesInside();
}

void ApplicationController::setOpenArchivesInside(bool enabled)
{
    m_config->setOpenArchivesInside(enabled);
}

bool ApplicationController::inRecents() const
{
    return m_activeTab && m_activeTab->currentUrl().scheme() == QLatin1String("recent");
}

void ApplicationController::showInFolder(int row)
{
    if (!m_activeTab)
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid())
        return;

    const QUrl url(index.data(FileListModel::UrlRole).toString());
    if (!url.isLocalFile())
        return;

    const QUrl folder = PathUtils::parent(url);
    if (!QFileInfo(folder.toLocalFile()).isDir()) {
        setStatus(QCoreApplication::translate("Ooze", "La carpeta contenedora ya no existe"));
        return;
    }

    m_activeTab->start(folder, index.data(FileListModel::NameRole).toString());
}

bool ApplicationController::canPaste() const
{
    if (!m_activeTab || !m_activeTab->currentUrl().isLocalFile())
        return false;
    if (!m_clipboardUrls.isEmpty())
        return true;

    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    if (mime && mime->hasImage())
        return true;
    if (!mime || !mime->hasUrls())
        return false;

    for (const QUrl &url : mime->urls()) {
        if (url.isLocalFile())
            return true;
    }
    return false;
}

QString ApplicationController::themeMode() const
{
    return m_config->themeMode();
}

QString ApplicationController::paletteId() const
{
    return m_config->paletteId();
}

QString ApplicationController::iconTheme() const
{
    return m_config->iconTheme();
}

double ApplicationController::uiFontScale() const
{
    return m_config->fontScale();
}

int ApplicationController::fontSizeSetting() const
{
    return m_config->fontSize();
}

QString ApplicationController::version() const
{
    return QCoreApplication::applicationVersion();
}

QString ApplicationController::homepage() const
{
    return QStringLiteral(OOZE_FILES_HOMEPAGE);
}

bool ApplicationController::systemDark() const
{
    return m_systemDark;
}

bool ApplicationController::effectiveDark() const
{
    const QString mode = m_config->themeMode();
    if (mode == QStringLiteral("dark"))
        return true;
    if (mode == QStringLiteral("light"))
        return false;
    return m_systemDark;
}

QString ApplicationController::activeStyle() const
{
    return m_config->activeStyle();
}

QStringList ApplicationController::collapsedSections() const
{
    return m_config->collapsedSections();
}

void ApplicationController::toggleSection(const QString &key)
{
    m_config->toggleSection(key);
}

void ApplicationController::setActiveStyle(const QString &style)
{
    m_config->setActiveStyle(style);
}

QString ApplicationController::density() const
{
    return m_config->density();
}

bool ApplicationController::glass() const
{
    return m_config->glass();
}

int ApplicationController::glassOpacity() const
{
    return m_config->glassOpacity();
}

QString ApplicationController::gridStyle() const
{
    return m_config->gridStyle();
}

QString ApplicationController::iconSize() const
{
    return m_config->iconSize();
}

QString ApplicationController::uiFontFamily() const
{
    const QString configured = m_config->fontFamily();
    return configured.isEmpty() ? QGuiApplication::font().family() : configured;
}

QString ApplicationController::fontFamilySetting() const
{
    return m_config->fontFamily();
}

void ApplicationController::setFontFamilySetting(const QString &family)
{
    m_config->setFontFamily(family);
}

QString ApplicationController::viewMode() const
{
    return m_config->viewMode();
}

bool ApplicationController::showHidden() const
{
    return m_config->showHidden();
}

bool ApplicationController::singleClickOpen() const
{
    return m_config->singleClickOpen();
}

bool ApplicationController::thumbnails() const
{
    return m_config->thumbnails();
}

bool ApplicationController::infoPanel() const
{
    return m_config->infoPanel();
}

bool ApplicationController::lightweight() const
{
    return m_config->lightweight();
}

bool ApplicationController::canUndo() const
{
    return !m_undoBusy && m_undo.canUndo();
}

bool ApplicationController::canRedo() const
{
    return !m_undoBusy && m_undo.canRedo();
}

QString ApplicationController::undoText() const
{
    return m_undo.undoLabel();
}

QString ApplicationController::redoText() const
{
    return m_undo.redoLabel();
}

int ApplicationController::sortMode() const
{
    return m_config->sortMode();
}

bool ApplicationController::sortDescending() const
{
    return m_config->sortDescending();
}

QString ApplicationController::filterText() const
{
    return m_activeTab ? m_activeTab->filterText() : QString();
}

QString ApplicationController::terminalCommand() const
{
    return m_config->terminalCommand();
}

void ApplicationController::goTo(const QString &url)
{
    QUrl target(url);
    if (target.scheme().isEmpty()) {
        target = QUrl::fromLocalFile(url);
        if (!QFileInfo::exists(url)) {
            const QUrl inside = PathUtils::archiveUrlForLocalPath(QFile::encodeName(QDir::cleanPath(url)));
            if (inside.isValid())
                target = inside;
        }
    }
    goToUrl(target);
}

void ApplicationController::goToUrl(const QUrl &url)
{
    if (m_activeTab)
        m_activeTab->navigate(url, true);
}

void ApplicationController::goBack()
{
    if (m_activeTab)
        m_activeTab->goBack();
}

void ApplicationController::goForward()
{
    if (m_activeTab)
        m_activeTab->goForward();
}

void ApplicationController::goUp()
{
    if (m_activeTab)
        m_activeTab->goUp();
}

void ApplicationController::reload()
{
    if (m_activeTab)
        m_activeTab->reload();
}

void ApplicationController::newTab()
{
    openInNewTab({});
}

void ApplicationController::openInNewTab(const QString &url)
{
    const int limit = m_config->maxTabs();
    if (m_tabs.size() >= limit) {
        setStatus(tr("Máximo de %1 pestañas alcanzado").arg(limit));
        return;
    }

    QUrl target;
    if (url.trimmed().isEmpty()) {
        if (m_activeTab)
            target = m_activeTab->currentUrl();
    } else {
        target = QUrl(url);
        if (target.scheme().isEmpty())
            target = QUrl::fromLocalFile(url);
    }

    if (!target.isValid()) {
        setStatus(QCoreApplication::translate("Ooze", "La ruta no es válida"));
        return;
    }

    QString selectName;
    if (target.isLocalFile()) {
        const QFileInfo info(target.toLocalFile());
        if (info.isFile()) {
            selectName = info.fileName();
            target = QUrl::fromLocalFile(info.absolutePath());
        } else if (!info.isDir()) {
            setStatus(QCoreApplication::translate("Ooze", "La carpeta no existe"));
            return;
        }
    }

    TabController *tab = createTab(target, selectName);
    insertTab(tab, int(m_tabs.size()));
    activateTabInternal(int(m_tabs.size()) - 1);
}

void ApplicationController::openRowInNewTab(int row)
{
    if (!m_activeTab)
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid())
        return;

    openInNewTab(index.data(FileListModel::UrlRole).toString());
}

void ApplicationController::openRowInNewWindow(int row)
{
    if (!m_activeTab)
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid())
        return;

    openUrlInNewWindow(index.data(FileListModel::UrlRole).toString());
}

void ApplicationController::activateTab(int index)
{
    activateTabInternal(index);
}

void ApplicationController::duplicateTab(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    const int limit = m_config->maxTabs();
    if (m_tabs.size() >= limit) {
        setStatus(tr("Máximo de %1 pestañas alcanzado").arg(limit));
        return;
    }

    TabController *tab = createTab(m_tabs.at(index)->currentUrl());
    insertTab(tab, index + 1);
    activateTabInternal(index + 1);
}

void ApplicationController::closeTab(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    if (m_tabs.size() <= 1) {
        emit closeWindowRequested();
        return;
    }

    TabController *tab = m_tabs.at(index);
    const ClosedTab closed{tab->currentUrl(), index};

    if (tab == m_activeTab) {
        const int neighbor = index + 1 < m_tabs.size() ? index + 1 : index - 1;
        activateTabInternal(neighbor);
    }

    removeTabAt(index);

    m_closedTabs.append(closed);
    if (m_closedTabs.size() > 10)
        m_closedTabs.removeFirst();
    emit reopenStateChanged();
}

void ApplicationController::closeOtherTabs(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    if (index != m_activeIndex)
        activateTabInternal(index);

    for (int current = int(m_tabs.size()) - 1; current >= 0; --current) {
        if (current != index)
            closeTab(current);
    }
}

void ApplicationController::closeTabsToRight(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    for (int current = int(m_tabs.size()) - 1; current > index; --current)
        closeTab(current);
}

void ApplicationController::nextTab()
{
    if (m_tabs.size() < 2)
        return;
    activateTabInternal((m_activeIndex + 1) % int(m_tabs.size()));
}

void ApplicationController::previousTab()
{
    if (m_tabs.size() < 2)
        return;
    activateTabInternal((m_activeIndex - 1 + int(m_tabs.size())) % int(m_tabs.size()));
}

void ApplicationController::reopenClosedTab()
{
    const int limit = m_config->maxTabs();

    while (!m_closedTabs.isEmpty()) {
        const ClosedTab closed = m_closedTabs.takeLast();

        if (!closed.url.isValid())
            continue;
        if (closed.url.isLocalFile() && !QFileInfo(closed.url.toLocalFile()).isDir())
            continue;

        if (m_tabs.size() >= limit) {
            m_closedTabs.append(closed);
            setStatus(tr("Máximo de %1 pestañas alcanzado").arg(limit));
            break;
        }

        TabController *tab = createTab(closed.url);
        const int index = qBound(0, closed.index, int(m_tabs.size()));
        insertTab(tab, index);
        activateTabInternal(index);
        break;
    }

    emit reopenStateChanged();
}

void ApplicationController::copyTabPath(int index)
{
    if (index < 0 || index >= m_tabs.size())
        return;

    const QUrl url = m_tabs.at(index)->currentUrl();
    QGuiApplication::clipboard()->setText(url.isLocalFile() ? url.toLocalFile()
                                                            : url.toDisplayString());
    setStatus(QCoreApplication::translate("Ooze", "Ruta copiada"));
}

void ApplicationController::openRow(int row)
{
    if (!m_activeTab)
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid())
        return;

    const QUrl url(index.data(FileListModel::UrlRole).toString());
    const bool isDir = index.data(FileListModel::IsDirRole).toBool();

    if (isDir) {
        if (inTrash()) {
            const QUrl virtualUrl = TrashService::virtualUrlForPath(PathUtils::toLocalBytes(url));
            if (virtualUrl.isValid()) {
                m_activeTab->navigate(virtualUrl, true);
                return;
            }
        }
        m_activeTab->navigate(url, true);
        return;
    }

    if (PathUtils::isArchive(url)) {
        m_archiveOpener->open(url);
        return;
    }

    if (url.isLocalFile() && !QFileInfo(url.toLocalFile()).isReadable()) {
        setStatus(QCoreApplication::translate("Ooze", "No se puede abrir: no existe o no hay permiso de acceso"));
        return;
    }

    if (url.isLocalFile() && m_config->openArchivesInside()
        && Archive::isArchiveName(index.data(FileListModel::NameRole).toString())
        && !Archive::isVolumeName(index.data(FileListModel::NameRole).toString())) {
        m_activeTab->navigate(PathUtils::archiveUrl(PathUtils::toLocalBytes(PathUtils::normalized(url))), true);
        return;
    }

    if (!QDesktopServices::openUrl(url))
        setStatus(QCoreApplication::translate("Ooze", "No hay ninguna aplicación para abrir este archivo"));
}

void ApplicationController::openRowInTerminal(int row)
{
    if (!m_activeTab)
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    const QUrl url = index.isValid()
        ? QUrl(index.data(FileListModel::UrlRole).toString())
        : m_activeTab->currentUrl();

    if (!m_terminal->openAt(url, m_config->terminalCommand()))
        setStatus(m_terminal->lastError());
}

void ApplicationController::executeRow(int row, bool inTerminal)
{
    const QString path = localPathForRow(row);
    if (path.isEmpty())
        return;

    if (Executable::kindOf(path) == Executable::Kind::None) {
        setStatus(QCoreApplication::translate("Ooze", "No es un programa ni un script ejecutable"));
        return;
    }

    if (!Executable::isRunnable(path)) {
        setStatus(QCoreApplication::translate("Ooze", "No tiene permiso de ejecución"));
        return;
    }

    QString error;
    const bool started = inTerminal ? m_terminal->runProgram(path, m_config->terminalCommand())
                                    : Executable::run(path, &error);
    if (!started) {
        setStatus(inTerminal ? m_terminal->lastError() : error);
        return;
    }

    setStatus(QCoreApplication::translate("Ooze", "Ejecutando %1").arg(QFileInfo(path).fileName()));
}

void ApplicationController::makeRowExecutable(int row)
{
    const QString path = localPathForRow(row);
    if (path.isEmpty())
        return;

    QString error;
    if (!Executable::makeRunnable(path, &error)) {
        setStatus(error);
        return;
    }

    setStatus(QCoreApplication::translate("Ooze", "%1 ahora es ejecutable").arg(QFileInfo(path).fileName()));
}

QString ApplicationController::localPathForRow(int row) const
{
    if (!m_activeTab)
        return {};

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid() || index.data(FileListModel::IsDirRole).toBool())
        return {};

    const QUrl url(index.data(FileListModel::UrlRole).toString());
    return url.isLocalFile() ? url.toLocalFile() : QString();
}

QVariantMap ApplicationController::executableInfo(int row) const
{
    QVariantMap info;
    info.insert(QStringLiteral("kind"), QString());
    info.insert(QStringLiteral("runnable"), false);

    const QString path = localPathForRow(row);
    if (path.isEmpty())
        return info;

    switch (Executable::kindOf(path)) {
    case Executable::Kind::Binary:
        info.insert(QStringLiteral("kind"), QStringLiteral("binary"));
        break;
    case Executable::Kind::Script:
        info.insert(QStringLiteral("kind"), QStringLiteral("script"));
        break;
    case Executable::Kind::None:
        return info;
    }

    info.insert(QStringLiteral("runnable"), Executable::isRunnable(path));
    return info;
}

void ApplicationController::openCurrentInTerminal()
{
    if (!m_activeTab)
        return;

    if (!m_terminal->openAt(m_activeTab->currentUrl(), m_config->terminalCommand()))
        setStatus(m_terminal->lastError());
}

void ApplicationController::copyPath(int row)
{
    if (!m_activeTab)
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    const QUrl url = index.isValid()
        ? QUrl(index.data(FileListModel::UrlRole).toString())
        : m_activeTab->currentUrl();

    QGuiApplication::clipboard()->setText(url.isLocalFile() ? url.toLocalFile()
                                                            : url.toDisplayString());
    setStatus(QCoreApplication::translate("Ooze", "Ruta copiada"));
}

void ApplicationController::selectRow(int row, bool toggle, bool range)
{
    if (m_activeTab)
        m_activeTab->selectRow(row, toggle, range);
}

void ApplicationController::selectRows(const QVector<int> &rows, int mode)
{
    if (m_activeTab)
        m_activeTab->selectRows(rows, mode);
}

void ApplicationController::selectAll()
{
    if (m_activeTab)
        m_activeTab->selectAll();
}

void ApplicationController::clearSelection()
{
    if (m_activeTab)
        m_activeTab->clearSelection();
}

void ApplicationController::copySelection()
{
    if (!m_activeTab)
        return;

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.isEmpty())
        return;

    publishClipboard(urls, false);
    setStatus(countTextHelper(int(urls.size())));
}

void ApplicationController::cutSelection()
{
    if (!m_activeTab)
        return;
    if (inVirtualLocation()) {
        setStatus(QCoreApplication::translate("Ooze", "No disponible en esta ubicación"));
        return;
    }

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.isEmpty())
        return;

    publishClipboard(urls, true);
    setStatus(QCoreApplication::translate("Ooze", "%1 listo para mover").arg(countTextHelper(int(urls.size()))));
}

void ApplicationController::paste()
{
    if (!m_activeTab)
        return;

    const QUrl target = m_activeTab->currentUrl();
    if (!target.isLocalFile()) {
        setStatus(QCoreApplication::translate("Ooze", "No se puede pegar en esta ubicación"));
        return;
    }

    syncClipboard();

    const QVector<QUrl> sources = m_clipboardUrls;
    const bool cut = m_clipboardCut && !sources.isEmpty();

    if (sources.isEmpty()) {
        const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
        if (mime && mime->hasImage()) {
            emit imagePasteRequested(suggestedImageName());
            return;
        }
        setStatus(QCoreApplication::translate("Ooze", "El portapapeles no contiene archivos locales"));
        return;
    }

    m_pendingCutPaste = cut;
    if (cut)
        m_operations->move(sources, target);
    else
        m_operations->copy(sources, target);

    setStatus(cut ? QCoreApplication::translate("Ooze", "Moviendo…") : QCoreApplication::translate("Ooze", "Copiando…"));
}

void ApplicationController::trashSelection()
{
    if (!m_activeTab)
        return;
    if (inTrash()) {
        requestTrashDeletion();
        return;
    }
    if (inVirtualLocation()) {
        setStatus(QCoreApplication::translate("Ooze", "No disponible en esta ubicación"));
        return;
    }

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.isEmpty())
        return;
    m_operations->trash(urls);
    setStatus(QCoreApplication::translate("Ooze", "Enviando a la papelera…"));
}

void ApplicationController::deleteSelection()
{
    if (!m_activeTab)
        return;
    if (inTrash()) {
        requestTrashDeletion();
        return;
    }
    if (inVirtualLocation()) {
        setStatus(QCoreApplication::translate("Ooze", "No disponible en esta ubicación"));
        return;
    }

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.isEmpty())
        return;
    m_operations->remove(urls);
    setStatus(QCoreApplication::translate("Ooze", "Eliminando…"));
}

void ApplicationController::renameSelection(const QString &newName)
{
    if (!m_activeTab)
        return;
    if (inVirtualLocation()) {
        setStatus(QCoreApplication::translate("Ooze", "No disponible en esta ubicación"));
        return;
    }

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.size() != 1)
        return;
    m_operations->rename(urls.constFirst(), newName);
    setStatus(QCoreApplication::translate("Ooze", "Renombrando…"));
}

void ApplicationController::createFolder(const QString &name)
{
    if (!m_activeTab || !m_activeTab->currentUrl().isLocalFile())
        return;
    const QString target = name.isEmpty() ? suggestedFolderName() : name;
    m_operations->createDirectory(m_activeTab->currentUrl(), target);
    setStatus(QCoreApplication::translate("Ooze", "Creando carpeta…"));
}

void ApplicationController::createFile(const QString &name)
{
    if (!m_activeTab || !m_activeTab->currentUrl().isLocalFile())
        return;
    const QString target = name.isEmpty() ? suggestedFileName() : name;
    m_operations->createFile(m_activeTab->currentUrl(), target);
    setStatus(QCoreApplication::translate("Ooze", "Creando archivo…"));
}

void ApplicationController::pasteImage(const QString &name)
{
    if (!m_activeTab || !m_activeTab->currentUrl().isLocalFile()) {
        setStatus(QCoreApplication::translate("Ooze", "No se puede pegar en esta ubicación"));
        return;
    }

    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    const QImage image = (mime && mime->hasImage()) ? qvariant_cast<QImage>(mime->imageData())
                                                    : QImage();
    if (image.isNull()) {
        setStatus(QCoreApplication::translate("Ooze", "El portapapeles ya no contiene una imagen"));
        return;
    }

    const QString target = name.trimmed().isEmpty() ? suggestedImageName() : name.trimmed();
    m_operations->saveImage(m_activeTab->currentUrl(), target, image);
    setStatus(QCoreApplication::translate("Ooze", "Guardando imagen…"));
}

QString ApplicationController::suggestedImageName() const
{
    if (!m_activeTab)
        return {};

    const QString suffix = QStringLiteral(".png");
    const QString base = QCoreApplication::translate("Ooze", "Captura %1")
                             .arg(QDateTime::currentDateTime().toString(QStringLiteral("yyyy-MM-dd HH-mm-ss")));
    QString name = FileOperations::suggestedName(m_activeTab->currentUrl(), base + suffix, false);
    if (name.endsWith(suffix))
        name.chop(suffix.size());
    return name;
}

bool ApplicationController::addPlace(const QString &url)
{
    const QUrl target(url);
    if (!target.isLocalFile() || !QFileInfo(target.toLocalFile()).isDir())
        return false;

    const bool added = m_config->addPlace(target.toLocalFile());
    setStatus(added ? tr("«%1» añadida a Lugares").arg(QFileInfo(target.toLocalFile()).fileName())
                    : tr("Esa carpeta ya está en Lugares"));
    return added;
}

bool ApplicationController::addPlaceForRow(int row)
{
    if (!m_activeTab)
        return false;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid() || !index.data(FileListModel::IsDirRole).toBool())
        return false;

    return addPlace(index.data(FileListModel::UrlRole).toString());
}

bool ApplicationController::addCurrentFolderToPlaces()
{
    if (!m_activeTab)
        return false;
    return addPlace(m_activeTab->currentUrl().toString());
}

void ApplicationController::removePlace(const QString &url)
{
    const QUrl target(url);
    if (target.isLocalFile())
        m_config->removePlace(target.toLocalFile());
}

void ApplicationController::resolveConflict(int id, int decision, bool applyToAll)
{
    m_operations->resolveConflict(id, decision, applyToAll);
}

bool ApplicationController::canMovePlace(const QString &id, int delta) const
{
    const QStringList ids = Places::orderedIds(m_places);
    const int from = int(ids.indexOf(id));
    if (from < 0)
        return false;
    const int target = from + delta;
    return target >= 0 && target < ids.size();
}

bool ApplicationController::movePlaceBy(const QString &id, int delta)
{
    if (!canMovePlace(id, delta))
        return false;
    const int from = int(Places::orderedIds(m_places).indexOf(id));
    return movePlace(id, delta < 0 ? from + delta : from + delta + 1);
}

bool ApplicationController::movePlace(const QString &id, int insertIndex)
{
    QStringList ids = Places::orderedIds(m_places);
    const int from = int(ids.indexOf(id));
    if (from < 0)
        return false;

    int target = std::clamp(insertIndex, 0, int(ids.size()));
    if (target > from)
        --target;
    if (target == from)
        return false;

    ids.move(from, target);

    QStringList order = ids;
    for (const QString &known : m_config->placesOrder()) {
        if (!order.contains(known))
            order.append(known);
    }
    m_config->setPlacesOrder(order);
    return true;
}

void ApplicationController::rebuildPlaces()
{
    m_places = Places::build(m_config->customPlaces(), m_config->placesOrder());
    emit placesChanged();
}

bool ApplicationController::isCustomPlace(const QString &url) const
{
    const QUrl target(url);
    if (!target.isLocalFile())
        return false;

    const QString path = QDir::cleanPath(target.toLocalFile());
    for (const QVariant &value : m_config->customPlaces()) {
        if (value.toMap().value(QStringLiteral("path")).toString() == path)
            return true;
    }
    return false;
}

void ApplicationController::openDevice(const QString &objectPath)
{
    for (const QVariant &value : m_deviceMonitor->devices()) {
        const QVariantMap device = value.toMap();
        if (device.value(QStringLiteral("objectPath")).toString() != objectPath)
            continue;

        if (device.value(QStringLiteral("mounted")).toBool()) {
            goToUrl(QUrl::fromLocalFile(device.value(QStringLiteral("mountPoint")).toString()));
        } else {
            m_pendingDeviceOpen = objectPath;
            setStatus(tr("Montando «%1»…").arg(device.value(QStringLiteral("name")).toString()));
            m_deviceMonitor->mount(objectPath);
        }
        return;
    }
}

void ApplicationController::unmountDevice(const QString &objectPath)
{
    m_deviceMonitor->unmount(objectPath);
}

void ApplicationController::ejectDevice(const QString &objectPath)
{
    m_deviceMonitor->eject(objectPath);
}

bool ApplicationController::networkSetting() const
{
    return m_config->networkEnabled();
}

void ApplicationController::setNetworkSetting(bool enabled)
{
    m_config->setNetworkEnabled(enabled);
}

bool ApplicationController::networkRestartNeeded() const
{
    return m_config->networkEnabled() != (m_network != nullptr);
}

QString ApplicationController::networkProblem() const
{
    if (!m_network || m_network->available())
        return {};
    return m_network->unavailableReason();
}

QVariantList ApplicationController::networkItems() const
{
    QVariantList items;
    if (!m_network)
        return items;

    const QVector<Network::MountInfo> mounts = m_network->mounts();
    QStringList usedKeys;

    auto describe = [&](const QString &name, const QString &url, bool saved) {
        const QString key = Network::keyOf(url);
        QVariantMap item;
        item.insert(QStringLiteral("name"), name);
        item.insert(QStringLiteral("url"), url);
        item.insert(QStringLiteral("saved"), saved);
        item.insert(QStringLiteral("icon"), Network::iconFor(Network::schemeOf(url)));
        item.insert(QStringLiteral("mounted"), false);
        item.insert(QStringLiteral("mountUrl"), QString());
        for (const Network::MountInfo &info : mounts) {
            if (info.key() != key)
                continue;
            item.insert(QStringLiteral("mounted"), true);
            item.insert(QStringLiteral("mountUrl"), QUrl::fromLocalFile(info.path).toString());
            usedKeys.append(key);
            break;
        }
        items.append(item);
    };

    for (const QVariant &value : m_config->networkLocations()) {
        const QVariantMap entry = value.toMap();
        describe(entry.value(QStringLiteral("name")).toString(),
                 entry.value(QStringLiteral("url")).toString(), true);
    }

    for (const Network::MountInfo &info : mounts) {
        if (usedKeys.contains(info.key()))
            continue;
        QUrl plain(info.url());
        plain.setUserName(QString());
        const QString url = plain.toString(QUrl::FullyEncoded);
        describe(Network::defaultName(url), url, false);
        usedKeys.append(info.key());
    }

    return items;
}

QVariantMap ApplicationController::checkNetworkUrl(const QString &input) const
{
    QString error;
    const QString url = Network::normalizeUrl(input, &error);
    QVariantMap result;
    result.insert(QStringLiteral("url"), url);
    result.insert(QStringLiteral("error"), error);
    result.insert(QStringLiteral("name"), url.isEmpty() ? QString() : Network::defaultName(url));
    return result;
}

void ApplicationController::connectNetwork(const QString &input, const QString &user,
                                           const QString &password, bool save, const QString &name,
                                           bool remember)
{
    if (!m_network)
        return;

    QString error;
    const QString url = Network::normalizeUrl(input, &error);
    if (url.isEmpty()) {
        emit errorOccurred(error);
        return;
    }

    const QString cleanUser = user.trimmed();
    if (save)
        m_config->addNetworkLocation(url, name.trimmed().isEmpty() ? Network::defaultName(url) : name, cleanUser);

    // Si ya está montada no se usan las credenciales, así que no hay nada que verificar ni que guardar.
    m_login = {};
    if (!m_network->findMount(url))
        m_login = PendingLogin{url, cleanUser, password, remember};

    m_pendingNetwork = url;
    setStatus(tr("Conectando a «%1»…").arg(Network::defaultName(url)));
    m_network->mount(url, user, password);
}

void ApplicationController::finishNetworkLogin(const QString &url, bool success)
{
    if (m_login.url.isEmpty() || m_login.url != url)
        return;

    const PendingLogin login = std::exchange(m_login, PendingLogin{});
    if (!success || !m_config->hasNetworkLocation(url))
        return;

    // El servidor aceptó los datos: el usuario se guarda en la ubicación (no es secreto)...
    if (!login.user.isEmpty())
        m_config->setNetworkLocationUser(url, login.user);

    // ...y la contraseña, solo si lo pidió y solo en el llavero del sistema.
    if (!m_networkSecrets || !m_networkSecrets->available())
        return;
    const QString key = Network::keyOf(url);
    if (!login.remember)
        m_networkSecrets->clear(key);
    else if (!login.user.isEmpty() && !login.password.isEmpty())
        m_networkSecrets->store(key, login.user, login.password,
                                tr("Ooze Files: %1").arg(Network::defaultName(url)));
}

QString ApplicationController::networkUserFor(const QString &url) const
{
    return m_config->networkLocationUser(url);
}

bool ApplicationController::networkSecretsAvailable() const
{
    return m_networkSecrets && m_networkSecrets->available();
}

bool ApplicationController::networkDiscovering() const
{
    return m_network && m_network->discovering();
}

void ApplicationController::discoverNetwork()
{
    if (!m_network || m_network->discovering())
        return;
    m_networkDiscoveryError.clear();
    m_network->discover();
}

void ApplicationController::openNetwork(const QString &url)
{
    if (!m_network)
        return;

    if (const std::optional<Network::MountInfo> info = m_network->findMount(url)) {
        goToUrl(QUrl::fromLocalFile(info->path + Network::subPathOf(url)));
        return;
    }

    m_pendingNetwork = url;
    m_login = {};
    setStatus(tr("Conectando a «%1»…").arg(Network::defaultName(url)));

    const QString user = m_config->networkLocationUser(url);
    if (user.isEmpty() || !m_networkSecrets || !m_networkSecrets->available()) {
        m_network->mount(url, user, QString());
        return;
    }

    // Usuario guardado: la contraseña, si se recordó, sale del llavero del sistema.
    m_networkSecrets->lookup(Network::keyOf(url), user, [this, url, user](const QString &password) {
        if (m_network)
            m_network->mount(url, user, password);
    });
}

void ApplicationController::disconnectNetwork(const QString &url)
{
    if (m_network)
        m_network->unmount(url);
}

void ApplicationController::forgetNetwork(const QString &url)
{
    m_config->removeNetworkLocation(url);
    // Al quitar la ubicación también se borra su contraseña del llavero.
    if (m_networkSecrets)
        m_networkSecrets->clear(Network::keyOf(url));
}

void ApplicationController::restartApplication()
{
    m_config->save();

    const QString program = QCoreApplication::applicationFilePath();
    const bool started = QProcess::startDetached(
        QStringLiteral("/bin/sh"),
        {QStringLiteral("-c"), QStringLiteral("sleep 0.8; exec \"$0\""), program});
    if (!started) {
        emit errorOccurred(tr("No se pudo reiniciar Ooze Files. Ábrelo de nuevo a mano."));
        return;
    }
    QCoreApplication::quit();
}

QVariantList ApplicationController::defaultAppStates() const
{
    return OpenWith::defaultAppStates();
}

bool ApplicationController::setDefaultApp(const QString &categoryId, const QString &appId)
{
    QString error;
    if (!OpenWith::setDefault(categoryId, appId, &error)) {
        setStatus(error);
        emit errorOccurred(error);
        return false;
    }

    setStatus(tr("Aplicación predeterminada actualizada"));
    return true;
}

QVariantMap ApplicationController::previewCurrentFolder() const
{
    return FilePreview::describe(currentUrl());
}

QVariantMap ApplicationController::previewCurrentFolderWithSize() const
{
    return FilePreview::describe(currentUrl(), true);
}

QVariantList ApplicationController::compressFormats()
{
    if (!m_archiveFormatsReady) {
        m_archiveFormats = Archive::availableFormats();
        m_archiveFormatsReady = true;
    }
    return m_archiveFormats;
}

bool ApplicationController::isArchiveRow(int row) const
{
    if (!m_activeTab)
        return false;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid() || index.data(FileListModel::IsDirRole).toBool())
        return false;

    return Archive::isArchiveName(index.data(FileListModel::NameRole).toString());
}

void ApplicationController::compressSelection(const QString &formatId)
{
    compressSelectionAs(formatId, QString());
}

void ApplicationController::compressSelectionAs(const QString &formatId, const QString &name,
                                                const QString &password, int volumeMegabytes)
{
    if (!m_activeTab)
        return;
    if (inVirtualLocation()) {
        setStatus(QCoreApplication::translate("Ooze", "No disponible en esta ubicación"));
        return;
    }

    const QVector<QUrl> urls = m_activeTab->selectedUrlsInOrder();
    if (urls.isEmpty())
        return;

    m_operations->compress(urls, formatId, name, password, volumeMegabytes);
    setStatus(tr("Comprimiendo…"));
}

QString ApplicationController::suggestedArchiveName() const
{
    if (!m_activeTab)
        return {};
    return FileOperations::suggestedArchiveBase(m_activeTab->selectedUrlsInOrder());
}

QVariantMap ApplicationController::archiveTarget(const QString &name, const QString &formatId,
                                                 bool split) const
{
    QVariantMap result;
    QString error;
    QString fileName;

    if (m_activeTab) {
        fileName = FileOperations::archiveTargetName(m_activeTab->selectedUrlsInOrder(), name,
                                                     formatId, &error, split);
    }

    QString wanted = name.trimmed();
    const QString suffix = Archive::suffixForFormat(formatId);
    if (!suffix.isEmpty() && wanted.endsWith(suffix, Qt::CaseInsensitive))
        wanted.chop(suffix.size());
    wanted = wanted.trimmed() + suffix;
    if (split)
        wanted += QStringLiteral(".001");

    result.insert(QStringLiteral("fileName"), fileName);
    result.insert(QStringLiteral("error"), error);
    result.insert(QStringLiteral("exists"), !fileName.isEmpty() && fileName != wanted);
    return result;
}

void ApplicationController::extractRow(int row)
{
    if (!isArchiveRow(row) || !m_activeTab || inVirtualLocation())
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    m_operations->extract(QUrl(index.data(FileListModel::UrlRole).toString()));
    setStatus(tr("Extrayendo…"));
}

void ApplicationController::extractSelectionHere()
{
    if (!m_activeTab || !inArchive())
        return;

    QVector<QUrl> members;
    const QVariantList entries = m_activeTab->selectedEntries();
    for (const QVariant &value : entries)
        members.append(QUrl(value.toMap().value(QStringLiteral("url")).toString()));

    if (members.isEmpty())
        return;

    m_pendingOpen = QUrl();
    m_pendingBase = m_activeTab->currentUrl();
    m_pendingMembers = members;
    m_pendingWrap = false;
    m_operations->extractMembers(m_pendingBase, members);
    setStatus(tr("Extrayendo…"));
}

void ApplicationController::submitArchivePassphrase(const QString &passphrase)
{
    if (m_pendingExtract.isValid()) {
        m_operations->extract(std::exchange(m_pendingExtract, QUrl()), passphrase);
        setStatus(tr("Extrayendo…"));
        return;
    }

    QByteArray archivePath;
    const QUrl source = m_pendingOpen.isValid() ? m_pendingOpen : m_pendingBase;
    if (!PathUtils::parseArchiveUrl(source, &archivePath, nullptr))
        return;

    ArchiveReader::setPassphrase(archivePath, passphrase);

    if (m_pendingOpen.isValid()) {
        const QUrl member = std::exchange(m_pendingOpen, QUrl());
        m_archiveOpener->open(member);
    } else if (!m_pendingMembers.isEmpty()) {
        m_operations->extractMembers(m_pendingBase, m_pendingMembers, m_pendingWrap);
        setStatus(tr("Extrayendo…"));
    }
}

void ApplicationController::cancelArchivePassphrase()
{
    m_pendingExtract = QUrl();
    m_pendingOpen = QUrl();
    m_pendingMembers.clear();
    setStatus({});
}

void ApplicationController::extractArchiveHere()
{
    if (!m_activeTab || !inArchive())
        return;

    QByteArray archivePath;
    if (!PathUtils::parseArchiveUrl(m_activeTab->currentUrl(), &archivePath, nullptr))
        return;

    if (archivePath.toLower().endsWith(".zip")) {
        const ArchiveReader::IndexPtr index = ArchiveReader::loadIndex(archivePath, nullptr, nullptr);
        if (index) {
            bool encrypted = false;
            for (const ArchiveIndex::Node &node : index->nodes()) {
                if (node.encrypted) {
                    encrypted = true;
                    break;
                }
            }

            QVector<QUrl> members;
            if (const std::vector<int> *roots = index->children(std::string())) {
                for (const int child : *roots) {
                    members.append(PathUtils::archiveUrl(
                        archivePath, ArchiveReader::fromStd(index->nodes()[std::size_t(child)].path)));
                }
            }

            if (encrypted && !members.isEmpty()) {
                m_pendingOpen = QUrl();
                m_pendingBase = PathUtils::archiveUrl(archivePath);
                m_pendingMembers = members;
                m_pendingWrap = true;
                m_operations->extractMembers(m_pendingBase, members, true);
                setStatus(tr("Extrayendo…"));
                return;
            }
        }
    }

    m_operations->extract(PathUtils::fromLocalBytes(archivePath));
    setStatus(tr("Extrayendo…"));
}

void ApplicationController::undo()
{
    if (m_undoBusy || !m_undo.canUndo())
        return;

    if (m_operations->busy()) {
        setStatus(tr("Hay una operación en curso"));
        return;
    }

    if (m_operationTab.isNull())
        m_operationTab = m_activeTab;

    m_undoBusy = true;
    emit undoStateChanged();
    m_operations->applyJournal(m_undo.nextUndo(), true);
}

void ApplicationController::redo()
{
    if (m_undoBusy || !m_undo.canRedo())
        return;

    if (m_operations->busy()) {
        setStatus(tr("Hay una operación en curso"));
        return;
    }

    if (m_operationTab.isNull())
        m_operationTab = m_activeTab;

    m_undoBusy = true;
    emit undoStateChanged();
    m_operations->applyJournal(m_undo.nextRedo(), false);
}

QVariantList ApplicationController::openWithApps(int row) const
{
    const QString mime = openWithMime(row);
    return mime.isEmpty() ? QVariantList() : OpenWith::appsForMime(mime);
}

QVariantList ApplicationController::openWithOtherApps(int row) const
{
    const QString mime = openWithMime(row);
    return mime.isEmpty() ? QVariantList() : OpenWith::otherApps(mime);
}

QString ApplicationController::openWithMime(int row) const
{
    if (!m_activeTab)
        return {};

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid())
        return {};

    const QUrl url(index.data(FileListModel::UrlRole).toString());
    if (!url.isLocalFile())
        return {};

    if (index.data(FileListModel::IsDirRole).toBool())
        return QStringLiteral("inode/directory");

    return mimeForIndex(index);
}

QVariantMap ApplicationController::openWithCatalog(int row) const
{
    const QString mime = openWithMime(row);
    if (mime.isEmpty() || !m_activeTab)
        return {};

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    const QStringList recent = m_config->recentApps();

    QVariantList apps = OpenWith::catalog(mime);
    for (QVariant &value : apps) {
        QVariantMap app = value.toMap();
        app.insert(QStringLiteral("recentRank"), recent.indexOf(app.value(QStringLiteral("id")).toString()));
        value = app;
    }

    QVariantMap result;
    result.insert(QStringLiteral("row"), row);
    result.insert(QStringLiteral("name"), index.data(FileListModel::NameRole).toString());
    result.insert(QStringLiteral("mime"), mime);
    result.insert(QStringLiteral("mimeName"), QMimeDatabase().mimeTypeForName(mime).comment());
    result.insert(QStringLiteral("apps"), apps);
    return result;
}

void ApplicationController::openRowWith(int row, const QString &appId)
{
    openRowWithApp(row, appId, false);
}

void ApplicationController::openRowWithApp(int row, const QString &appId, bool remember)
{
    if (!m_activeTab)
        return;

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid())
        return;

    const QUrl url(index.data(FileListModel::UrlRole).toString());
    QString error;
    if (!OpenWith::launch(appId, mimeForIndex(index), {url}, &error)) {
        setStatus(error);
        return;
    }

    m_config->noteRecentApp(appId);

    if (!remember)
        return;

    const QString mime = openWithMime(row);
    if (!OpenWith::setDefaultForMime(mime, appId, &error)) {
        setStatus(error);
        return;
    }

    setStatus(tr("Aplicación predeterminada actualizada"));
}

QVariantMap ApplicationController::previewRow(int row) const
{
    return m_activeTab ? m_activeTab->previewRow(row) : QVariantMap();
}

QVariantMap ApplicationController::previewRowWithSize(int row) const
{
    if (!m_activeTab)
        return {};

    const QModelIndex index = m_activeTab->proxy()->index(row, 0);
    if (!index.isValid())
        return {};

    return FilePreview::describe(QUrl(index.data(FileListModel::UrlRole).toString()), true);
}

QVariantMap ApplicationController::selectionSummary() const
{
    QVariantMap out;
    if (!m_activeTab)
        return out;

    QVector<SelectionSummary::Item> items;
    const QVector<int> rows = m_activeTab->selectedRows();
    items.reserve(rows.size());
    for (const int row : rows) {
        const QModelIndex index = m_activeTab->proxy()->index(row, 0);
        if (!index.isValid())
            continue;

        SelectionSummary::Item item;
        item.isDirectory = index.data(FileListModel::IsDirRole).toBool();
        item.size = index.data(FileListModel::SizeRole).toLongLong();
        item.mime = index.data(FileListModel::MimeRole).toString();
        item.modified = index.data(FileListModel::ModifiedRole).toDateTime();
        items.append(item);
    }

    const SelectionSummary::Totals totals = SelectionSummary::summarize(items);

    QVariantList categories;
    for (int i = 0; i < SelectionSummary::kCategoryCount; ++i) {
        if (totals.categories[size_t(i)] == 0)
            continue;
        QVariantMap entry;
        entry.insert(QStringLiteral("id"), SelectionSummary::categoryId(SelectionSummary::Category(i)));
        entry.insert(QStringLiteral("count"), totals.categories[size_t(i)]);
        categories.append(entry);
    }

    const auto dateText = [](const QDateTime &value) {
        return value.isValid() ? QLocale().toString(value, QLocale::ShortFormat) : QString();
    };

    out.insert(QStringLiteral("files"), totals.files);
    out.insert(QStringLiteral("folders"), totals.folders);
    out.insert(QStringLiteral("bytes"), totals.bytes);
    out.insert(QStringLiteral("sizeText"), QLocale().formattedDataSize(totals.bytes));
    out.insert(QStringLiteral("incomplete"), totals.incomplete);
    out.insert(QStringLiteral("categories"), categories);
    out.insert(QStringLiteral("newestText"), dateText(totals.newest));
    out.insert(QStringLiteral("oldestText"), dateText(totals.oldest));
    return out;
}

QVariantMap ApplicationController::describePath(const QString &path) const
{
    return FilePreview::describe(QUrl::fromLocalFile(path));
}

QVariantList ApplicationController::imageMetadata(const QString &path) const
{
    return FilePreview::imageMetadata(path);
}

QString ApplicationController::formatBytes(qint64 bytes) const
{
    return QLocale().formattedDataSize(bytes);
}

void ApplicationController::copyText(const QString &text)
{
    QGuiApplication::clipboard()->setText(text);
    setStatus(QCoreApplication::translate("Ooze", "Ruta copiada"));
}

bool ApplicationController::setFileMode(const QString &path, int mode)
{
    QString error;
    if (FilePermissions::setMode(path, mode, &error))
        return true;

    setStatus(error);
    return false;
}

bool ApplicationController::setFileExecutable(const QString &path, bool enabled)
{
    QString error;
    if (FilePermissions::setExecutable(path, enabled, &error))
        return true;

    setStatus(error);
    return false;
}

void ApplicationController::startFolderSize(const QString &path)
{
    m_folderSize->start(path);
}

void ApplicationController::cancelFolderSize()
{
    m_folderSize->cancel();
}

QVariantList ApplicationController::selectedEntries() const
{
    return m_activeTab ? m_activeTab->selectedEntries() : QVariantList();
}

QStringList ApplicationController::currentNames() const
{
    return m_activeTab ? m_activeTab->currentNames() : QStringList();
}

void ApplicationController::renameEntries(const QVariantList &entries)
{
    QVector<QUrl> sources;
    QStringList names;
    sources.reserve(entries.size());
    names.reserve(entries.size());

    for (const QVariant &value : entries) {
        const QVariantMap entry = value.toMap();
        const QString url = entry.value(QStringLiteral("url")).toString();
        const QString name = entry.value(QStringLiteral("name")).toString();
        if (url.isEmpty() || name.isEmpty())
            return;
        sources.append(QUrl(url));
        names.append(name);
    }

    if (sources.isEmpty())
        return;

    m_operations->renameBatch(sources, names);
}

void ApplicationController::openSearchResult(const QString &url, bool isDirectory)
{
    const QUrl target(url);
    if (!target.isValid())
        return;

    if (isDirectory) {
        goToUrl(target);
        return;
    }

    if (!QDesktopServices::openUrl(target))
        setStatus(QCoreApplication::translate("Ooze", "No hay ninguna aplicación para abrir este archivo"));
}

bool ApplicationController::isSelected(int row) const
{
    return m_activeTab && m_activeTab->isSelected(row);
}

QVector<int> ApplicationController::selectedRows() const
{
    return m_activeTab ? m_activeTab->selectedRows() : QVector<int>();
}

QString ApplicationController::suggestedFolderName() const
{
    return m_activeTab ? m_activeTab->suggestedFolderName() : QString();
}

QString ApplicationController::suggestedFileName() const
{
    return m_activeTab ? m_activeTab->suggestedFileName() : QString();
}

QString ApplicationController::dragUriList(int row) const
{
    return m_activeTab ? m_activeTab->dragUriList(row) : QString();
}

void ApplicationController::dropUrls(const QList<QUrl> &urls, int action,
                                     const QString &targetUrl)
{
    const QUrl target = targetUrl.isEmpty()
        ? (m_activeTab ? m_activeTab->currentUrl() : QUrl())
        : QUrl(targetUrl);

    if (target.scheme() == QLatin1String("trash")) {
        trashUrls(urls);
        return;
    }

    if (!target.isValid() || !target.isLocalFile()) {
        setStatus(QCoreApplication::translate("Ooze", "No se puede soltar en esta ubicación"));
        return;
    }

    QVector<QUrl> sources;
    sources.reserve(urls.size());
    for (const QUrl &url : urls) {
        if (url.isLocalFile())
            sources.append(url);
    }

    if (sources.isEmpty()) {
        setStatus(QCoreApplication::translate("Ooze", "Solo se admiten archivos locales"));
        return;
    }

    switch (Qt::DropAction(action)) {
    case Qt::MoveAction:
        m_operations->move(sources, target);
        setStatus(QCoreApplication::translate("Ooze", "Moviendo…"));
        break;
    case Qt::LinkAction:
        m_operations->link(sources, target);
        setStatus(QCoreApplication::translate("Ooze", "Enlazando…"));
        break;
    default:
        m_operations->copy(sources, target);
        setStatus(QCoreApplication::translate("Ooze", "Copiando…"));
        break;
    }
}

void ApplicationController::setThemeMode(const QString &mode)
{
    const bool wasDark = effectiveDark();
    m_config->setThemeMode(mode);
    emit effectiveDarkChanged();
    if (effectiveDark() != wasDark)
        bumpIconRevision();
}

void ApplicationController::setPaletteId(const QString &id)
{
    m_config->setPaletteId(id);
}

QString ApplicationController::language() const
{
    return m_config->language();
}

void ApplicationController::setLanguage(const QString &language)
{
    m_config->setLanguage(language);
}

void ApplicationController::setDensity(const QString &density)
{
    m_config->setDensity(density);
}

void ApplicationController::setFontSizeSetting(int pixels)
{
    m_config->setFontSize(pixels);
}

void ApplicationController::setGlass(bool enabled)
{
    m_config->setGlass(enabled);
}

void ApplicationController::setGlassOpacity(int percent)
{
    m_config->setGlassOpacity(percent);
}

void ApplicationController::setGridStyle(const QString &style)
{
    m_config->setGridStyle(style);
}

void ApplicationController::setIconSize(const QString &size)
{
    m_config->setIconSize(size);
}

void ApplicationController::setViewMode(const QString &mode)
{
    m_config->setViewMode(mode);
}

void ApplicationController::setShowHidden(bool show)
{
    m_config->setShowHidden(show);
}

void ApplicationController::setInfoPanel(bool enabled)
{
    m_config->setInfoPanel(enabled);
}

void ApplicationController::setLightweight(bool enabled)
{
    m_config->setLightweight(enabled);
}

void ApplicationController::setThumbnails(bool enabled)
{
    m_config->setThumbnails(enabled);
}

void ApplicationController::setSingleClickOpen(bool enabled)
{
    m_config->setSingleClickOpen(enabled);
}

void ApplicationController::setSortMode(int mode)
{
    m_config->setSortMode(mode);
}

void ApplicationController::setSortDescending(bool descending)
{
    m_config->setSortDescending(descending);
}

void ApplicationController::setTerminalCommand(const QString &command)
{
    if (m_config->terminalCommand() == command)
        return;
    m_config->setTerminalCommand(command);
    emit terminalCommandChanged();
}

void ApplicationController::setFilterText(const QString &text)
{
    if (m_activeTab)
        m_activeTab->setFilterText(text);
}

void ApplicationController::handleExternalOpen(const QUrl &url, bool select)
{
    if (!m_activeTab)
        return;

    QUrl target = url;
    QString selectName;
    if (select && target.isLocalFile()) {
        const QFileInfo info(target.toLocalFile());
        if (info.isFile()) {
            selectName = info.fileName();
            target = QUrl::fromLocalFile(info.absolutePath());
        }
    }

    m_activeTab->start(target, selectName);
}

void ApplicationController::openLocation(const QUrl &folder, const QString &selectName,
                                         bool replaceActive)
{
    if (!m_activeTab || !folder.isValid())
        return;

    if (replaceActive) {
        m_activeTab->start(folder, selectName);
        return;
    }

    const QUrl wanted = folder.adjusted(QUrl::StripTrailingSlash);
    for (int index = 0; index < m_tabs.size(); ++index) {
        TabController *tab = m_tabs.at(index);
        if (tab->currentUrl().adjusted(QUrl::StripTrailingSlash) != wanted)
            continue;

        activateTabInternal(index);
        tab->start(folder, selectName);
        return;
    }

    const int limit = m_config->maxTabs();
    if (m_tabs.size() >= limit) {
        setStatus(tr("Máximo de %1 pestañas alcanzado").arg(limit));
        return;
    }

    TabController *tab = createTab(folder, selectName);
    insertTab(tab, int(m_tabs.size()));
    activateTabInternal(int(m_tabs.size()) - 1);
}

void ApplicationController::openThemesFolder()
{
    const QString directory = ThemeStore::themesDirectory();
    if (!QDir().mkpath(directory)) {
        setStatus(QCoreApplication::translate("Ooze", "No se pudo crear la carpeta de paletas"));
        return;
    }

    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(directory)))
        setStatus(QCoreApplication::translate("Ooze", "No se pudo abrir la carpeta de paletas"));
}

void ApplicationController::openConfigFile()
{
    const QString path = m_config->configPath();
    if (!QFileInfo::exists(path) || !QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
        setStatus(QCoreApplication::translate("Ooze", "No se pudo abrir config.json"));
}

void ApplicationController::openConfigFolder()
{
    const QString directory = QFileInfo(m_config->configPath()).absolutePath();
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(directory)))
        setStatus(QCoreApplication::translate("Ooze", "No se pudo abrir la carpeta de configuración"));
}

void ApplicationController::bumpIconRevision()
{
    ++m_iconRevision;
    emit iconRevisionChanged();
}

void ApplicationController::setStatus(const QString &message)
{
    if (m_activeTab)
        m_activeTab->setStatus(message);
}

void ApplicationController::clearPendingSelection()
{
    if (m_activeTab)
        m_activeTab->clearPendingSelection();
}

int ApplicationController::rowForName(const QString &name) const
{
    return m_activeTab ? m_activeTab->rowForName(name) : -1;
}

void ApplicationController::publishClipboard(const QVector<QUrl> &urls, bool cut)
{
    m_clipboardUrls = urls;
    m_clipboardCut = cut;
    m_pendingCutPaste = false;
    rebuildClipboardKeys();

    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        auto *mime = new QMimeData;
        QList<QUrl> list;
        QStringList paths;
        QByteArray gnome = cut ? QByteArrayLiteral("cut") : QByteArrayLiteral("copy");
        for (const QUrl &url : urls) {
            list.append(url);
            paths.append(url.toLocalFile());
            gnome += '\n' + url.toEncoded();
        }
        mime->setUrls(list);
        mime->setText(paths.join(QLatin1Char('\n')));
        mime->setData(QStringLiteral("x-special/gnome-copied-files"), gnome);
        mime->setData(QStringLiteral("application/x-kde-cutselection"), cut ? "1" : "0");

        m_publishingClipboard = true;
        clipboard->setMimeData(mime);
        m_publishingClipboard = false;
    }

    emit clipboardChanged();
}

void ApplicationController::syncClipboard()
{
    if (m_publishingClipboard)
        return;

    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard)
        return;

    QVector<QUrl> urls;
    bool cut = false;

    if (const QMimeData *mime = clipboard->mimeData(); mime && mime->hasUrls()) {
        for (const QUrl &url : mime->urls()) {
            if (url.isLocalFile())
                urls.append(url);
        }

        if (mime->hasFormat(QStringLiteral("application/x-kde-cutselection")))
            cut = mime->data(QStringLiteral("application/x-kde-cutselection")).trimmed() == "1";
        else if (mime->hasFormat(QStringLiteral("x-special/gnome-copied-files")))
            cut = mime->data(QStringLiteral("x-special/gnome-copied-files")).startsWith("cut");
    }

    cut = cut && !urls.isEmpty();
    if (urls == m_clipboardUrls && cut == m_clipboardCut)
        return;

    m_clipboardUrls = urls;
    m_clipboardCut = cut;
    rebuildClipboardKeys();
    emit clipboardChanged();
}

void ApplicationController::rebuildClipboardKeys()
{
    m_clipboardKeys.clear();
    for (const QUrl &url : std::as_const(m_clipboardUrls))
        m_clipboardKeys.insert(url.toString());
}

int ApplicationController::clipboardMark(const QString &url) const
{
    if (m_clipboardKeys.isEmpty() || !m_clipboardKeys.contains(url))
        return 0;
    return m_clipboardCut ? 2 : 1;
}

void ApplicationController::clearCutClipboard()
{
    if (!m_clipboardCut && m_clipboardUrls.isEmpty())
        return;

    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        m_publishingClipboard = true;
        clipboard->clear();
        m_publishingClipboard = false;
    }

    m_clipboardUrls.clear();
    m_clipboardKeys.clear();
    m_clipboardCut = false;
    m_pendingCutPaste = false;
    emit clipboardChanged();
}
