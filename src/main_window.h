/*
 * main_window.h - main window for the Lore Audacious interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_MAIN_WINDOW_H
#define LORE_MAIN_WINDOW_H

#include <QMainWindow>
#include <QString>

#include "player_bridge.h"

class QLabel;
class QSlider;
class QToolButton;
class ElidedLabel;
class StationSurface;
class PortholeWidget;
class SonarWidget;

class MainWindow final : public QMainWindow
{
public:
    explicit MainWindow(QWidget * parent = nullptr);
    ~MainWindow() override;

    void startLiveUpdates();
    void stopLiveUpdates();

protected:
    void closeEvent(QCloseEvent * event) override;

private:
    void refreshTrack(const TrackSnapshot & snapshot);
    void refreshState(const TrackSnapshot & snapshot);
    void refreshPosition(int timeMs, int lengthMs);
    void refreshVolume(int volume, bool muted);
    void onSeekPressed();
    void onSeekReleased();
    void onSeekMoved(int value);
    void onVolumeChanged(int value);
    void onMuteClicked();

    bool m_dragActive = false;
    int m_dragEntry = -1;
    bool m_updatingVolume = false;

    PlayerBridge m_bridge;   // first data member; value member, never parented

    QLabel * m_status = nullptr;
    ElidedLabel * m_title = nullptr;
    ElidedLabel * m_artist = nullptr;
    ElidedLabel * m_album = nullptr;
    QToolButton * m_prev = nullptr;
    QToolButton * m_playPause = nullptr;
    QToolButton * m_stop = nullptr;
    QToolButton * m_next = nullptr;
    QSlider * m_seek = nullptr;
    QLabel * m_timeLabel = nullptr;
    QToolButton * m_mute = nullptr;
    QSlider * m_volume = nullptr;
    QLabel * m_volumeLabel = nullptr;
};

#endif
