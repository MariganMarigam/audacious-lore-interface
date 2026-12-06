/*
 * watch_log.h - Watch Log playlist pane for the Lore Audacious interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_WATCH_LOG_H
#define LORE_WATCH_LOG_H

#include <QString>
#include <QTimer>
#include <QVector>
#include <QWidget>

#include <functional>

#include <libaudcore/hook.h>

#include "playlist_model.h"
#include "theme.h"

class QLabel;
class QLineEdit;
class QModelIndex;
class QStackedWidget;
class QTabBar;
class QTableView;
class QTimer;
class QToolButton;

class WatchLogWidget final : public QWidget
{
public:
    explicit WatchLogWidget(const Theme & theme, QWidget * parent = nullptr);
    ~WatchLogWidget() override;

    void setOnSelectionChanged(std::function<void()> callback);
    void setOnCloseRequested(std::function<void()> callback);
    void refreshNow();

protected:
    void showEvent(QShowEvent * event) override;

private:
    void post(std::function<void()> fn);
    void scheduleRefresh();
    void syncTabs();
    void rebuildTabs();
    void showPlaylist(int index);
    void updateFooter();
    void updateEmptyState();
    void onHook();
    void onTabChanged(int index);
    void onSearchChanged();
    void onSearchTimer();
    void onActivated(const QModelIndex & index);
    void onCurrentRowChanged(const QModelIndex & current,
                             const QModelIndex & previous);
    void onNewPlaylist();
    void onRenamePlaylist();
    void onDeletePlaylist();
    void onAddFiles();
    void onRemoveSelected();
    void onSavePlaylist();
    void focusCurrentEntry(bool force);
    QString tabTitle(int index) const;
    int currentRow() const;

    PlaylistTableModel * m_model = nullptr;
    PlaylistFilterProxy * m_proxy = nullptr;
    QTabBar * m_tabs = nullptr;
    QVector<Playlist> m_tabPlaylists;
    QTableView * m_view = nullptr;
    QStackedWidget * m_stack = nullptr;
    QLabel * m_empty = nullptr;
    QLabel * m_count = nullptr;
    QLabel * m_duration = nullptr;
    QLabel * m_format = nullptr;
    QLineEdit * m_search = nullptr;
    QToolButton * m_close = nullptr;
    QTimer m_refreshTimer;
    QTimer m_searchTimer;
    std::function<void()> m_onSelectionChanged;
    std::function<void()> m_onCloseRequested;
    bool m_tabsUpdating = false;
    bool m_syncingSelection = false;
    bool m_ready = false;
    int m_lastFocusKey = -1;
    bool m_forceFocus = false;
    Theme m_theme;

    HookReceiver<WatchLogWidget> m_hUpdate;
    HookReceiver<WatchLogWidget> m_hPosition;
    HookReceiver<WatchLogWidget> m_hActivate;
    HookReceiver<WatchLogWidget> m_hPlaying;
    HookReceiver<WatchLogWidget> m_hTitle;
};

#endif
