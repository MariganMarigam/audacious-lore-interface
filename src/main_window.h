/*
 * main_window.h - main window for the Lore Audacious interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_MAIN_WINDOW_H
#define LORE_MAIN_WINDOW_H

#include <QMainWindow>
#include <QPixmap>
#include <QString>

#include <libaudqt/dock.h>

#include "player_bridge.h"

class QAction;
class QDockWidget;
class QEvent;
class QMenu;
class QLabel;
class QResizeEvent;
class QShowEvent;
class QSlider;
class QToolButton;
class ElidedLabel;
class StationSurface;
class PortholeWidget;
class SonarWidget;
class StatusIndicator;
class WatchLogWidget;

class MainWindow final : public QMainWindow, public audqt::DockHost
{
public:
    explicit MainWindow(QWidget * parent = nullptr);
    ~MainWindow() override;

    void startLiveUpdates();
    void stopLiveUpdates();

    void add_dock_item(audqt::DockItem * item) override;
    void focus_dock_item(audqt::DockItem * item) override;
    void remove_dock_item(audqt::DockItem * item) override;

protected:
    void closeEvent(QCloseEvent * event) override;
    void resizeEvent(QResizeEvent * event) override;
    void showEvent(QShowEvent * event) override;
    bool eventFilter(QObject * object, QEvent * event) override;

private:
    void updateVisualSizes();
    void setWatchLogVisible(bool visible);
    void setEqualizerVisible(bool visible);
    void setVisualizerVisible(bool visible);
    void restoreSettings();
    void saveSettings();
    void buildSystemMenu();
    void refreshShellState();

    void refreshTrack(const TrackSnapshot & snapshot);
    void refreshState(const TrackSnapshot & snapshot);
    void refreshPosition(int timeMs, int lengthMs);
    void refreshVolume(int volume, bool muted);
    void onSeekPressed();
    void onSeekReleased();
    void onSeekMoved(int value);
    void onVolumeChanged(int value);
    void onMuteClicked();
    void syncRepeatShuffle();
    void refreshAlbumArt();

    PlayerBridge m_bridge;   // first data member; value member, never parented

    bool m_dragActive = false;
    int m_dragEntry = -1;
    bool m_updatingVolume = false;

    StatusIndicator * m_status = nullptr;
    ElidedLabel * m_title = nullptr;
    ElidedLabel * m_artist = nullptr;
    QToolButton * m_prev = nullptr;
    QToolButton * m_playPause = nullptr;
    QToolButton * m_stop = nullptr;
    QToolButton * m_next = nullptr;
    QToolButton * m_repeat = nullptr;
    QToolButton * m_shuffle = nullptr;
    QSlider * m_seek = nullptr;
    QLabel * m_timeLabel = nullptr;
    QToolButton * m_mute = nullptr;
    QSlider * m_volume = nullptr;
    QLabel * m_volumeLabel = nullptr;
    QLabel * m_deckLabel = nullptr;

    QDockWidget * m_watchDock = nullptr;
    int m_watchLogHeight = 0;
    bool m_dockSizing = false;
    StationSurface * m_station = nullptr;
    QWidget * m_centerRow = nullptr;
    PortholeWidget * m_porthole = nullptr;
    SonarWidget * m_sonar = nullptr;
    QToolButton * m_logButton = nullptr;
    WatchLogWidget * m_watchLog = nullptr;
    int m_visualSide = 0;
    QPixmap m_albumArt;
    QString m_artKey;

    QToolButton * m_systemButton = nullptr;
    QMenu * m_systemMenu = nullptr;
    QAction * m_playPauseAction = nullptr;
    QAction * m_stopAction = nullptr;
    QAction * m_watchLogAction = nullptr;
    QAction * m_eqAction = nullptr;
    QAction * m_visAction = nullptr;
    bool m_visPreferred = true;
    bool m_dockHostRegistered = false;
    bool m_shuttingDown = false;

    HookReceiver<MainWindow> m_hRepeat;
    HookReceiver<MainWindow> m_hShuffle;
    HookReceiver<MainWindow> m_hPlaybackReady;
    HookReceiver<MainWindow> m_hArtReady;
};

#endif
