#pragma once

#include "vfs/VfsTypes.h"

#include <QObject>
#include <QSet>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

class DirectoryLoader;
class DirectoryWatcher;
class QAbstractItemModel;
class FileListModel;
class FileListProxyModel;

// Per-tab state: model, proxy, history, selection, filter, status and watcher.
// Global services (config, clipboard, undo, file operations) stay in
// ApplicationController. Only the active tab is attached to the shared loader.
class TabController : public QObject
{
    Q_OBJECT

    Q_PROPERTY(QAbstractItemModel *files READ files CONSTANT)
    Q_PROPERTY(QUrl currentUrl READ currentUrl NOTIFY currentUrlChanged)
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentUrlChanged)
    Q_PROPERTY(QString title READ title NOTIFY titleChanged)
    Q_PROPERTY(QVariantList breadcrumb READ breadcrumb NOTIFY currentUrlChanged)
    Q_PROPERTY(bool canGoBack READ canGoBack NOTIFY historyChanged)
    Q_PROPERTY(bool canGoForward READ canGoForward NOTIFY historyChanged)
    Q_PROPERTY(int itemCount READ itemCount NOTIFY itemCountChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString statusMessage READ statusMessage NOTIFY statusMessageChanged)
    Q_PROPERTY(int selectionCount READ selectionCount NOTIFY selectionChanged)
    Q_PROPERTY(int selectionRevision READ selectionRevision NOTIFY selectionChanged)
    Q_PROPERTY(QString filterText READ filterText WRITE setFilterText NOTIFY filterTextChanged)
    Q_PROPERTY(bool inTrash READ inTrash NOTIFY currentUrlChanged)
    Q_PROPERTY(bool inRecents READ inRecents NOTIFY currentUrlChanged)
    Q_PROPERTY(bool infoColumns READ infoColumns NOTIFY currentUrlChanged)

public:
    explicit TabController(DirectoryLoader *loader, QObject *parent = nullptr);
    ~TabController() override;

    [[nodiscard]] FileListModel *model() const { return m_model; }
    [[nodiscard]] FileListProxyModel *proxy() const { return m_proxy; }
    [[nodiscard]] QAbstractItemModel *files() const;
    [[nodiscard]] bool inTrash() const;
    [[nodiscard]] bool inRecents() const;
    [[nodiscard]] bool infoColumns() const;

    [[nodiscard]] QUrl currentUrl() const { return m_currentUrl; }
    [[nodiscard]] QString currentPath() const;
    [[nodiscard]] QString title() const;
    [[nodiscard]] QVariantList breadcrumb() const;
    [[nodiscard]] bool canGoBack() const;
    [[nodiscard]] bool canGoForward() const;
    [[nodiscard]] int itemCount() const;
    [[nodiscard]] QString freeSpaceText() const;
    [[nodiscard]] qreal usedSpaceFraction() const;
    [[nodiscard]] bool loading() const { return m_loading; }
    [[nodiscard]] QString statusMessage() const { return m_statusMessage; }
    [[nodiscard]] QString pendingSelection() const { return m_pendingSelection; }
    [[nodiscard]] int selectionCount() const { return int(m_selectedUrls.size()); }
    [[nodiscard]] int selectionRevision() const { return m_selectionRevision; }
    [[nodiscard]] bool canRenameSelection() const { return m_selectedUrls.size() == 1 && m_currentUrl.isLocalFile(); }
    [[nodiscard]] bool selectedIsDirectory() const;
    [[nodiscard]] QString selectedName() const;
    [[nodiscard]] QString filterText() const;

    [[nodiscard]] bool isActive() const { return m_active; }
    [[nodiscard]] bool isDirty() const { return m_dirty; }
    [[nodiscard]] bool isLoaded() const { return m_loaded; }
    [[nodiscard]] bool isPartial() const { return m_partial; }

    void start(const QUrl &url, const QString &selectName = {});
    void navigate(const QUrl &url, bool recordHistory);
    Q_INVOKABLE void goBack();
    Q_INVOKABLE void goForward();
    Q_INVOKABLE void goUp();
    void reload();

    // Loader lifecycle. activate() binds this tab to the shared loader and
    // loads only when needed; deactivate() cancels and marks pending work.
    void activate();
    void deactivate();
    void refresh();
    void markDirty();
    void refreshAfterOperation();

    void setShowHidden(bool show);
    void setSortMode(int mode);
    void setSortDescending(bool descending);

    Q_INVOKABLE void selectRow(int row, bool toggle, bool range);
    Q_INVOKABLE void selectRows(const QVector<int> &rows, int mode);
    Q_INVOKABLE void selectAll();
    Q_INVOKABLE void clearSelection();
    [[nodiscard]] Q_INVOKABLE bool isSelected(int row) const;
    [[nodiscard]] Q_INVOKABLE QVector<int> selectedRows() const;
    [[nodiscard]] QVector<QUrl> selectedUrlsInOrder() const;
    [[nodiscard]] int rowForUrl(const QString &url) const;
    [[nodiscard]] int rowForName(const QString &name) const;
    [[nodiscard]] QVariantList selectedEntries() const;
    [[nodiscard]] QStringList currentNames() const;
    [[nodiscard]] QString suggestedFolderName() const;
    [[nodiscard]] QString suggestedFileName() const;
    [[nodiscard]] Q_INVOKABLE QString dragUriList(int row) const;
    [[nodiscard]] Q_INVOKABLE QVariantMap previewRow(int row) const;

    void setFilterText(const QString &text);
    void setPendingSelection(const QString &name);
    void clearPendingSelection();
    void setStatus(const QString &message);

signals:
    void currentUrlChanged();
    void titleChanged();
    void historyChanged();
    void itemCountChanged();
    void selectionChanged();
    void statusMessageChanged();
    void pendingSelectionChanged();
    void filterTextChanged();
    void loadingChanged();
    void selectRowRequested(int row);

private:
    void connectLoader();
    void onLoadStarted(const QUrl &directory);
    void onLoadFinished(const QUrl &directory, const VfsError &error);
    void onStatsFinished();
    void handleDirectoryGone();
    void trySelectPending();
    void pruneSelection();
    void notifySelection();
    void setLoading(bool loading);

    DirectoryLoader *m_loader = nullptr;
    FileListModel *m_model = nullptr;
    FileListProxyModel *m_proxy = nullptr;
    DirectoryWatcher *m_watcher = nullptr;

    QUrl m_currentUrl;
    QVector<QUrl> m_history;
    int m_historyIndex = -1;

    QSet<QString> m_selectedUrls;
    QString m_anchorUrl;
    int m_selectionRevision = 0;

    QString m_statusMessage;
    QString m_pendingSelection;

    bool m_active = false;
    bool m_loaded = false;
    bool m_dirty = false;
    bool m_partial = false;
    bool m_settled = false;
    bool m_loading = false;
    bool m_refreshing = false;
    bool m_refreshPending = false;
    bool m_directoryGone = false;
};
