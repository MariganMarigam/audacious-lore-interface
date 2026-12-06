/*
 * player_bridge.cc - audcore bridge for the Lore Audacious interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include "player_bridge.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QThread>

#include <algorithm>
#include <climits>

#include <libaudcore/drct.h>
#include <libaudcore/objects.h>
#include <libaudcore/playlist.h>

#include "playlist_model.h"

PlayerBridge::PlayerBridge(QObject * parent) : QObject(parent) {}

PlayerBridge::~PlayerBridge() = default;

void PlayerBridge::setCallbacks(TrackCb track, StateCb state,
                                PositionCb position, VolumeCb volume)
{
    m_trackCb = std::move(track);
    m_stateCb = std::move(state);
    m_positionCb = std::move(position);
    m_volumeCb = std::move(volume);
}

TrackSnapshot PlayerBridge::snapshot() const { return m_last; }

int PlayerBridge::currentEntry() const { return aud_drct_get_position(); }

bool PlayerBridge::isSeekable() const
{
    return aud_drct_get_ready() && aud_drct_get_length() > 0;
}

void PlayerBridge::refreshNow() { applySnapshot(true); }

void PlayerBridge::start() { m_tick.start(); }

void PlayerBridge::stop() { m_tick.stop(); }

void PlayerBridge::playPause()
{
    aud_drct_play_pause();
    refreshNow();
}

void PlayerBridge::stopPlayback()
{
    aud_drct_stop();
    refreshNow();
}

void PlayerBridge::previous()
{
    aud_drct_pl_prev();
    refreshNow();
}

void PlayerBridge::next()
{
    aud_drct_pl_next();
    refreshNow();
}

void PlayerBridge::post(std::function<void()> fn)
{
    if (QThread::currentThread() == QCoreApplication::instance()->thread())
        fn();
    else
        QMetaObject::invokeMethod(this, std::move(fn), Qt::QueuedConnection);
}

TrackSnapshot PlayerBridge::readSnapshot()
{
    TrackSnapshot s;
    s.playing = aud_drct_get_playing();
    s.ready = aud_drct_get_ready();
    s.paused = aud_drct_get_paused();

    if (s.ready)
    {
        Tuple t = aud_drct_get_tuple();

        s.title = lore::qstr(t.get_str(Tuple::Title));
        if (s.title.isEmpty())
            s.title = lore::qstr(t.get_str(Tuple::FormattedTitle));
        if (s.title.isEmpty())
            s.title = QStringLiteral("Unknown signal");

        s.artist = lore::qstr(t.get_str(Tuple::Artist));
        if (s.artist.isEmpty())
            s.artist = QStringLiteral("Unknown artist");

        s.album = lore::qstr(t.get_str(Tuple::Album));

        s.timeMs = aud_drct_get_time();
        s.lengthMs = aud_drct_get_length();
    }
    else if (s.playing)
    {
        s.title = QStringLiteral("Acquiring signal");
        s.artist = QStringLiteral("Unknown artist");
        s.album.clear();
        s.timeMs = 0;
        s.lengthMs = -1;
    }
    else
    {
        Playlist pl = Playlist::active_playlist();
        int idx = pl.get_focus();
        if (idx < 0)
            idx = pl.get_position();
        if (idx < 0 && pl.n_entries() > 0)
            idx = 0;
        lore::EntryInfo e = lore::read_entry(pl, idx);
        if (e.valid)
        {
            s.title = e.rawTitle.isEmpty() ? QStringLiteral("Unknown signal")
                                           : e.rawTitle;
            s.artist = e.artist.isEmpty() ? QStringLiteral("Unknown artist")
                                          : e.artist;
            s.album = e.album;
            s.lengthMs =
                (e.lengthMs > 0 && e.lengthMs <= INT_MAX) ? (int) e.lengthMs : -1;
            s.timeMs = 0;
        }
        else
        {
            s.title = QStringLiteral("No signal");
            s.artist = QStringLiteral("Unknown artist");
            s.album.clear();
            s.timeMs = 0;
            s.lengthMs = -1;
        }
    }

    s.volume = std::clamp(aud_drct_get_volume_main(), 0, 100);

    if (m_muted && s.volume > 0)
        m_muted = false;
    s.muted = m_muted;

    return s;
}

void PlayerBridge::applySnapshot(bool force)
{
    if (!m_haveLast)
        force = true;

    const TrackSnapshot s = readSnapshot();

    const bool trackChanged = force || s.title != m_last.title ||
                              s.artist != m_last.artist ||
                              s.album != m_last.album;
    const bool stateChanged = force || s.playing != m_last.playing ||
                              s.ready != m_last.ready ||
                              s.paused != m_last.paused;
    const bool positionChanged = force || s.timeMs != m_last.timeMs ||
                                 s.lengthMs != m_last.lengthMs;
    const bool volumeChanged = force || s.volume != m_last.volume ||
                               s.muted != m_last.muted;

    if (trackChanged && m_trackCb)
        m_trackCb(s);
    if (stateChanged && m_stateCb)
        m_stateCb(s);
    if (positionChanged && m_positionCb)
        m_positionCb(s.timeMs, s.lengthMs);
    if (volumeChanged && m_volumeCb)
        m_volumeCb(s.volume, s.muted);

    m_last = s;
    m_haveLast = true;
}

void PlayerBridge::emitTrack()
{
    if (m_trackCb)
        m_trackCb(readSnapshot());
}

void PlayerBridge::emitState()
{
    if (m_stateCb)
        m_stateCb(readSnapshot());
}

void PlayerBridge::emitPosition()
{
    if (m_positionCb)
    {
        const TrackSnapshot s = readSnapshot();
        m_positionCb(s.timeMs, s.lengthMs);
    }
}

void PlayerBridge::emitVolume()
{
    if (m_volumeCb)
    {
        const int volume = std::clamp(aud_drct_get_volume_main(), 0, 100);
        m_volumeCb(volume, m_muted);
    }
}

void PlayerBridge::onTick() { post([this] { applySnapshot(false); }); }

void PlayerBridge::onPlaybackBegin()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::onPlaybackReady()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::onPlaybackStop()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::onPlaybackPause()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::onPlaybackUnpause()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::onPlaybackSeek()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::onTitleChange()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::onTupleChange()
{
    post([this] { applySnapshot(false); });
}

void PlayerBridge::seek(int timeMs)
{
    const int clamped = timeMs < 0 ? 0 : timeMs;
    aud_drct_seek(clamped);
    refreshNow();
}

void PlayerBridge::setVolume(int volume)
{
    const int clamped = std::clamp(volume, 0, 100);
    m_muted = false;
    aud_drct_set_volume_main(clamped);
    emitVolume();
}

void PlayerBridge::toggleMute()
{
    const int v = aud_drct_get_volume_main();

    if (!m_muted)
    {
        m_savedVolume = (v > 0 ? v : 50);
        aud_drct_set_volume_main(0);
        m_muted = true;
    }
    else
    {
        aud_drct_set_volume_main(m_savedVolume);
        m_muted = false;
    }

    emitVolume();
}
