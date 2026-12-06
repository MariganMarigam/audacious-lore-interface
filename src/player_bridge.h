/*
 * player_bridge.h - audcore bridge for the Lore Audacious interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_PLAYER_BRIDGE_H
#define LORE_PLAYER_BRIDGE_H

#include <QObject>
#include <QString>

#include <functional>

#include <libaudcore/hook.h>
#include <libaudcore/tuple.h>

struct TrackSnapshot
{
    bool playing = false;
    bool ready = false;
    bool paused = false;
    QString title;
    QString artist;
    QString album;
    int timeMs = 0;
    int lengthMs = -1;
    int volume = 0;
    bool muted = false;
};

class PlayerBridge final : public QObject
{
public:
    using TrackCb = std::function<void(const TrackSnapshot &)>;
    using StateCb = std::function<void(const TrackSnapshot &)>;
    using PositionCb = std::function<void(int timeMs, int lengthMs)>;
    using VolumeCb = std::function<void(int volume, bool muted)>;

    explicit PlayerBridge(QObject * parent = nullptr);
    ~PlayerBridge() override;

    void setCallbacks(TrackCb track, StateCb state, PositionCb position,
                      VolumeCb volume);
    TrackSnapshot snapshot() const;
    int currentEntry() const;
    bool isSeekable() const;

    void refreshNow();
    void start();
    void stop();

    void playPause();
    void stopPlayback();
    void previous();
    void next();
    void seek(int timeMs);
    void setVolume(int volume);
    void toggleMute();

private:
    void post(std::function<void()> fn);
    void applySnapshot(bool force);
    TrackSnapshot readSnapshot();
    void emitTrack();
    void emitState();
    void emitPosition();
    void emitVolume();

    void onTick();
    void onPlaybackBegin();
    void onPlaybackReady();
    void onPlaybackStop();
    void onPlaybackPause();
    void onPlaybackUnpause();
    void onPlaybackSeek();
    void onTitleChange();
    void onTupleChange();

    TrackCb m_trackCb;
    StateCb m_stateCb;
    PositionCb m_positionCb;
    VolumeCb m_volumeCb;
    TrackSnapshot m_last;
    bool m_haveLast = false;
    bool m_muted = false;
    int m_savedVolume = 75;

    Timer<PlayerBridge> m_tick{TimerRate::Hz4, this, &PlayerBridge::onTick};
    HookReceiver<PlayerBridge> m_hBegin{"playback begin", this,
                                        &PlayerBridge::onPlaybackBegin};
    HookReceiver<PlayerBridge> m_hReady{"playback ready", this,
                                        &PlayerBridge::onPlaybackReady};
    HookReceiver<PlayerBridge> m_hStop{"playback stop", this,
                                       &PlayerBridge::onPlaybackStop};
    HookReceiver<PlayerBridge> m_hPause{"playback pause", this,
                                        &PlayerBridge::onPlaybackPause};
    HookReceiver<PlayerBridge> m_hUnpause{"playback unpause", this,
                                          &PlayerBridge::onPlaybackUnpause};
    HookReceiver<PlayerBridge> m_hSeek{"playback seek", this,
                                       &PlayerBridge::onPlaybackSeek};
    HookReceiver<PlayerBridge> m_hTitle{"title change", this,
                                        &PlayerBridge::onTitleChange};
    HookReceiver<PlayerBridge> m_hTuple{"tuple change", this,
                                        &PlayerBridge::onTupleChange};
};

#endif
