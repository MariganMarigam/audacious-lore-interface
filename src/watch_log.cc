/*
 * watch_log.cc - Watch Log playlist pane for the Lore Audacious interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include "watch_log.h"

#include <QCoreApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QMetaObject>
#include <QShowEvent>
#include <QSortFilterProxyModel>
#include <QStackedWidget>
#include <QTabBar>
#include <QTableView>
#include <QThread>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <QVector>

#include <libaudcore/drct.h>
#include <libaudcore/playlist.h>
#include <libaudqt/libaudqt.h>

#include "playlist_model.h"
#include "theme.h"

WatchLogWidget::WatchLogWidget(const Theme & theme, QWidget * parent)
    : QWidget(parent), m_refreshTimer(), m_searchTimer(), m_theme(theme),
      m_hUpdate(this, &WatchLogWidget::onHook),
      m_hPosition(this, &WatchLogWidget::onHook),
      m_hActivate(this, &WatchLogWidget::onHook),
      m_hPlaying(this, &WatchLogWidget::onHook),
      m_hTitle(this, &WatchLogWidget::onHook)
{
    setObjectName(QStringLiteral("watchLog"));
    setMinimumHeight(120);

    auto * layout = new QVBoxLayout(this);
    layout->setContentsMargins(12, 8, 12, 8);
    layout->setSpacing(6);

    auto * headerRow = new QWidget(this);
    headerRow->setFixedHeight(24);
    auto * headerLayout = new QHBoxLayout(headerRow);
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(6);

    auto * title = new QLabel(QStringLiteral("WATCH LOG"), headerRow);
    title->setObjectName(QStringLiteral("watchLogTitle"));

    m_search = new QLineEdit(headerRow);
    m_search->setObjectName(QStringLiteral("searchField"));
    m_search->setFixedWidth(260);
    m_search->setPlaceholderText(
        QStringLiteral("Search title, artist, album"));
    m_search->setAccessibleName(QStringLiteral("Search playlists"));

    m_close = new QToolButton(headerRow);
    m_close->setObjectName(QStringLiteral("watchLogClose"));
    m_close->setText(QStringLiteral("x"));
    m_close->setAutoRaise(true);
    m_close->setAccessibleName(QStringLiteral("Hide watch log"));
    m_close->setToolTip(QStringLiteral("Hide watch log"));

    headerLayout->addWidget(title);
    headerLayout->addStretch();
    headerLayout->addWidget(m_search);
    headerLayout->addWidget(m_close);
    layout->addWidget(headerRow);

    auto * actionRow = new QWidget(this);
    actionRow->setFixedHeight(24);
    auto * actionLayout = new QHBoxLayout(actionRow);
    actionLayout->setContentsMargins(0, 0, 0, 0);
    actionLayout->setSpacing(6);
    auto addAction = [&](const QString & label, const QString & tip, void (WatchLogWidget::*fn)()) {
        auto * b = new QToolButton(actionRow);
        b->setObjectName(QStringLiteral("logAction"));
        b->setText(label);
        b->setToolTip(tip);
        b->setAccessibleName(tip);
        b->setFocusPolicy(Qt::StrongFocus);
        connect(b, &QToolButton::clicked, this, fn);
        actionLayout->addWidget(b);
    };
    addAction(QStringLiteral("NEW"),   QStringLiteral("New playlist"),      &WatchLogWidget::onNewPlaylist);
    addAction(QStringLiteral("RENAME"),QStringLiteral("Rename playlist"),   &WatchLogWidget::onRenamePlaylist);
    addAction(QStringLiteral("DELETE"),QStringLiteral("Delete playlist"),   &WatchLogWidget::onDeletePlaylist);
    addAction(QStringLiteral("ADD"),   QStringLiteral("Add files"),         &WatchLogWidget::onAddFiles);
    addAction(QStringLiteral("REMOVE"),QStringLiteral("Remove selected"),   &WatchLogWidget::onRemoveSelected);
    addAction(QStringLiteral("SAVE"),  QStringLiteral("Save playlist"),     &WatchLogWidget::onSavePlaylist);
    actionLayout->addStretch();
    layout->addWidget(actionRow);

    m_tabs = new QTabBar(this);
    m_tabs->setObjectName(QStringLiteral("playlistTabs"));
    m_tabs->setFixedHeight(26);
    m_tabs->setExpanding(false);
    m_tabs->setUsesScrollButtons(true);
    m_tabs->setAccessibleName(QStringLiteral("Playlists"));
    layout->addWidget(m_tabs);

    m_stack = new QStackedWidget(this);
    m_stack->setObjectName(QStringLiteral("logStack"));

    m_view = new QTableView(m_stack);
    m_view->setObjectName(QStringLiteral("playlistTable"));
    m_view->setAccessibleName(QStringLiteral("Playlist entries"));
    m_view->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_view->setSelectionMode(QAbstractItemView::SingleSelection);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setWordWrap(false);
    m_view->setShowGrid(false);
    m_view->setAlternatingRowColors(true);
    m_view->verticalHeader()->setVisible(false);
    m_view->verticalHeader()->setDefaultSectionSize(22);
    m_view->horizontalHeader()->setHighlightSections(false);
    m_view->horizontalHeader()->setObjectName(
        QStringLiteral("playlistHeader"));

    m_empty = new QLabel(QStringLiteral("NO SIGNAL // LOG EMPTY"), m_stack);
    m_empty->setObjectName(QStringLiteral("logEmpty"));
    m_empty->setAlignment(Qt::AlignCenter);

    m_stack->addWidget(m_view);
    m_stack->addWidget(m_empty);
    layout->addWidget(m_stack, 1);

    auto * footerRow = new QWidget(this);
    footerRow->setFixedHeight(20);
    auto * footerLayout = new QHBoxLayout(footerRow);
    footerLayout->setContentsMargins(0, 0, 0, 0);
    footerLayout->setSpacing(6);

    m_count = new QLabel(QStringLiteral("0 entries"), footerRow);
    m_count->setObjectName(QStringLiteral("logCount"));
    m_duration = new QLabel(QStringLiteral("0:00"), footerRow);
    m_duration->setObjectName(QStringLiteral("logDuration"));
    auto * separator = new QLabel(QStringLiteral("//"), footerRow);
    separator->setObjectName(QStringLiteral("logSeparator"));
    m_format = new QLabel(QStringLiteral("--"), footerRow);
    m_format->setObjectName(QStringLiteral("logFormat"));

    footerLayout->addWidget(m_count);
    footerLayout->addStretch();
    footerLayout->addWidget(m_duration);
    footerLayout->addWidget(separator);
    footerLayout->addWidget(m_format);
    layout->addWidget(footerRow);

    m_model = new PlaylistTableModel(this);
    m_proxy = new PlaylistFilterProxy(m_model, this);
    m_view->setModel(m_proxy);
    m_model->setColors(theme.accent, theme.amber,
                       QColor(theme.accent.red(), theme.accent.green(),
                              theme.accent.blue(), 38));

    m_view->horizontalHeader()->setSectionResizeMode(
        PlaylistTableModel::ColIndex, QHeaderView::Fixed);
    m_view->horizontalHeader()->resizeSection(PlaylistTableModel::ColIndex, 44);
    m_view->horizontalHeader()->setSectionResizeMode(
        PlaylistTableModel::ColTitle, QHeaderView::Stretch);
    m_view->horizontalHeader()->setSectionResizeMode(
        PlaylistTableModel::ColArtist, QHeaderView::Interactive);
    m_view->horizontalHeader()->resizeSection(PlaylistTableModel::ColArtist,
                                              140);
    m_view->horizontalHeader()->setSectionResizeMode(
        PlaylistTableModel::ColAlbum, QHeaderView::Interactive);
    m_view->horizontalHeader()->resizeSection(PlaylistTableModel::ColAlbum, 140);
    m_view->horizontalHeader()->setSectionResizeMode(
        PlaylistTableModel::ColDuration, QHeaderView::Fixed);
    m_view->horizontalHeader()->resizeSection(PlaylistTableModel::ColDuration,
                                              72);

    m_refreshTimer.setSingleShot(true);
    m_refreshTimer.setInterval(50);
    connect(&m_refreshTimer, &QTimer::timeout, this,
            [this] { refreshNow(); });

    m_searchTimer.setSingleShot(true);
    m_searchTimer.setInterval(150);
    connect(&m_searchTimer, &QTimer::timeout, this,
            [this] { onSearchTimer(); });

    connect(m_tabs, &QTabBar::currentChanged, this,
            &WatchLogWidget::onTabChanged);
    connect(m_search, &QLineEdit::textChanged, this,
            &WatchLogWidget::onSearchChanged);
    connect(m_view, &QTableView::activated, this,
            &WatchLogWidget::onActivated);
    connect(m_view->selectionModel(), &QItemSelectionModel::currentRowChanged,
            this, &WatchLogWidget::onCurrentRowChanged);
    connect(m_close, &QToolButton::clicked, this, [this] {
        if (m_onCloseRequested)
            m_onCloseRequested();
    });

    m_hUpdate.connect("playlist update");
    m_hPosition.connect("playlist position");
    m_hActivate.connect("playlist activate");
    m_hPlaying.connect("playlist set playing");
    m_hTitle.connect("title change");
    m_ready = true;
}

WatchLogWidget::~WatchLogWidget()
{
    m_refreshTimer.stop();
    m_searchTimer.stop();
}

void WatchLogWidget::setOnSelectionChanged(std::function<void()> callback)
{
    m_onSelectionChanged = std::move(callback);
}

void WatchLogWidget::setOnCloseRequested(std::function<void()> callback)
{
    m_onCloseRequested = std::move(callback);
}

void WatchLogWidget::showEvent(QShowEvent * event)
{
    QWidget::showEvent(event);
    m_forceFocus = true;
    refreshNow();
}

void WatchLogWidget::post(std::function<void()> fn)
{
    if (QThread::currentThread() == QCoreApplication::instance()->thread())
        fn();
    else
        QMetaObject::invokeMethod(this, std::move(fn), Qt::QueuedConnection);
}

void WatchLogWidget::onHook()
{
    post([this] {
        if (m_ready)
            scheduleRefresh();
    });
}

void WatchLogWidget::scheduleRefresh()
{
    if (!isVisible())
        return;
    if (!m_refreshTimer.isActive())
        m_refreshTimer.start();
}

void WatchLogWidget::refreshNow()
{
    m_refreshTimer.stop();
    if (!isVisible())
        return;

    syncTabs();
    m_model->setPlaying(Playlist::playing_playlist() == m_model->playlist() &&
                        aud_drct_get_playing());
    m_model->refreshAll();
    updateFooter();
    updateEmptyState();

    if (m_view->selectionModel())
    {
        const QModelIndex source =
            m_proxy->mapToSource(m_view->selectionModel()->currentIndex());
        if (source.isValid() && source.row() >= m_model->rowCount())
        {
            m_syncingSelection = true;
            m_view->selectionModel()->clear();
            m_syncingSelection = false;
        }
    }

    focusCurrentEntry(m_forceFocus);
    m_forceFocus = false;
}

void WatchLogWidget::focusCurrentEntry(bool force)
{
    if (!isVisible() || !m_view->selectionModel())
        return;
    Playlist p = m_model->playlist();
    if (!p.exists())
        return;

    int row = -1;
    if (p == Playlist::playing_playlist() && aud_drct_get_playing())
        row = p.get_position();
    if (row < 0)
        row = p.get_focus();
    if (row < 0)
        row = p.get_position();
    if (row < 0 || row >= p.n_entries())
        return;

    const QModelIndex proxy = m_proxy->mapFromSource(m_model->index(row, 0));
    if (!proxy.isValid())
        return; // filtered out by search: leave the view untouched

    const int key = p.index() * 100000 + row;
    const bool lost = !m_view->currentIndex().isValid();
    if (!force && !lost && key == m_lastFocusKey)
        return;
    m_lastFocusKey = key;

    m_syncingSelection = true;
    m_view->setCurrentIndex(proxy);
    m_view->selectionModel()->select(
        proxy, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    m_syncingSelection = false;
    m_view->scrollTo(proxy, QAbstractItemView::PositionAtCenter);
}

void WatchLogWidget::syncTabs()
{
    const int n = Playlist::n_playlists();
    bool rebuild = m_tabs->count() != n;
    if (!rebuild)
    {
        for (int i = 0; i < n; ++i)
        {
            if (m_tabPlaylists.value(i) != Playlist::by_index(i))
            {
                rebuild = true;
                break;
            }
        }
    }

    if (rebuild)
    {
        rebuildTabs();
    }
    else
    {
        for (int i = 0; i < m_tabs->count(); ++i)
            m_tabs->setTabText(i, tabTitle(i));
    }

    const int active = Playlist::active_playlist().index();
    if (active >= 0 && active != m_tabs->currentIndex())
    {
        m_tabsUpdating = true;
        m_tabs->setCurrentIndex(active);
        m_tabsUpdating = false;
        showPlaylist(active);
    }
}

void WatchLogWidget::rebuildTabs()
{
    m_tabsUpdating = true;
    while (m_tabs->count() > 0)
        m_tabs->removeTab(0);
    m_tabPlaylists.clear();

    const int n = Playlist::n_playlists();
    for (int i = 0; i < n; ++i)
    {
        m_tabPlaylists.append(Playlist::by_index(i));
        m_tabs->addTab(tabTitle(i));
    }
    m_tabsUpdating = false;

    const int active = Playlist::active_playlist().index();
    if (active >= 0 && active < m_tabs->count())
    {
        m_tabsUpdating = true;
        m_tabs->setCurrentIndex(active);
        m_tabsUpdating = false;
        showPlaylist(active);
    }
}

void WatchLogWidget::showPlaylist(int index)
{
    Playlist p = Playlist::by_index(index);
    if (!p.exists())
        return;
    m_model->setPlaylist(p);
    updateFooter();
    updateEmptyState();
    focusCurrentEntry(true);
}

QString WatchLogWidget::tabTitle(int index) const
{
    Playlist p = Playlist::by_index(index);
    if (!p.exists())
        return QStringLiteral("Playlist %1").arg(index + 1);
    const QString t = lore::qstr(p.get_title());
    return t.isEmpty() ? QStringLiteral("Playlist %1").arg(index + 1) : t;
}

void WatchLogWidget::onTabChanged(int index)
{
    if (m_tabsUpdating || index < 0)
        return;
    Playlist p = Playlist::by_index(index);
    if (!p.exists())
        return;
    p.activate();
    showPlaylist(index);
}

void WatchLogWidget::onSearchChanged() { m_searchTimer.start(); }

void WatchLogWidget::onSearchTimer()
{
    m_proxy->setSearchText(m_search->text());
    updateFooter();
    updateEmptyState();
}

void WatchLogWidget::onActivated(const QModelIndex & index)
{
    if (!index.isValid())
        return;
    const int row = m_proxy->mapToSource(index).row();
    Playlist p = m_model->playlist();
    if (!p.exists() || row < 0 || row >= p.n_entries())
        return;
    p.set_position(row);
    p.start_playback();
}

void WatchLogWidget::onCurrentRowChanged(const QModelIndex & current,
                                         const QModelIndex & previous)
{
    Q_UNUSED(previous);
    if (m_syncingSelection || !current.isValid())
        return;
    const int row = m_proxy->mapToSource(current).row();
    Playlist p = m_model->playlist();
    if (!p.exists() || row < 0 || row >= p.n_entries())
        return;
    if (p.get_focus() != row)
        p.set_focus(row);
    if (m_onSelectionChanged && p == Playlist::active_playlist())
        m_onSelectionChanged();
}

void WatchLogWidget::onNewPlaylist()
{
    Playlist p = Playlist::new_playlist();
    p.activate();
    rebuildTabs();
    refreshNow();          // Step 9 will also focus/scroll the new current row
}

void WatchLogWidget::onRenamePlaylist()
{
    Playlist p = m_model->playlist();
    if (!p.exists())
        return;
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, QStringLiteral("Rename Playlist"), QStringLiteral("Name:"),
        QLineEdit::Normal, lore::qstr(p.get_title()), &ok);
    if (!ok)
        return;
    const QString trimmed = name.trimmed();
    if (!trimmed.isEmpty())
        p.set_title(trimmed.toUtf8().constData());
    rebuildTabs();
}

void WatchLogWidget::onDeletePlaylist()
{
    Playlist p = m_model->playlist();
    if (!p.exists())
        return;
    const auto answer = QMessageBox::question(
        this, QStringLiteral("Delete Playlist"),
        QStringLiteral("Delete \"%1\"?").arg(lore::qstr(p.get_title())),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes)
        return;
    p.remove_playlist();
    rebuildTabs();
    refreshNow();
}

void WatchLogWidget::onAddFiles()
{
    audqt::fileopener_show(audqt::FileMode::Add);
}

void WatchLogWidget::onRemoveSelected()
{
    Playlist p = m_model->playlist();
    if (!p.exists() || p.n_selected() <= 0)
        return;
    p.remove_selected();
}

void WatchLogWidget::onSavePlaylist()
{
    if (!m_model->playlist().exists())
        return;
    audqt::fileopener_show(audqt::FileMode::ExportPlaylist);
}

int WatchLogWidget::currentRow() const
{
    Playlist p = m_model->playlist();
    int row = p.get_focus();
    if (row < 0)
        row = p.get_position();
    if (row < 0 && p.n_entries() > 0)
        row = 0;
    if (row >= p.n_entries())
        row = -1;
    return row;
}

void WatchLogWidget::updateFooter()
{
    const int total = m_model->rowCount();
    const int shown = m_proxy->rowCount();
    m_count->setText(shown == total
                         ? QStringLiteral("%1 entries").arg(total)
                         : QStringLiteral("%1 / %2 entries")
                               .arg(shown)
                               .arg(total));
    m_duration->setText(lore::format_ms(m_model->playlist().total_length_ms()));

    const lore::EntryInfo e =
        lore::read_entry(m_model->playlist(), currentRow());
    m_format->setText(e.format.isEmpty() ? QStringLiteral("--") : e.format);
}

void WatchLogWidget::updateEmptyState()
{
    const int total = m_model->rowCount();
    const int shown = m_proxy->rowCount();

    if (total == 0)
    {
        m_empty->setText(QStringLiteral("NO SIGNAL // LOG EMPTY"));
        m_stack->setCurrentIndex(1);
    }
    else if (shown == 0)
    {
        m_empty->setText(QStringLiteral("NO MATCHES"));
        m_stack->setCurrentIndex(1);
    }
    else
    {
        m_stack->setCurrentIndex(0);
    }
}
