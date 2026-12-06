/*
 * playlist_model.h - playlist data helpers and Qt models for the Lore interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#ifndef LORE_PLAYLIST_MODEL_H
#define LORE_PLAYLIST_MODEL_H

#include <QAbstractTableModel>
#include <QColor>
#include <QFont>
#include <QSortFilterProxyModel>
#include <QString>
#include <QStringList>

#include <libaudcore/playlist.h>
#include <libaudcore/tuple.h>

namespace lore
{
QString qstr(const String & s);
QString format_ms(int64_t ms);

struct EntryInfo
{
    QString title, artist, album, format;
    QString rawTitle;
    int64_t lengthMs = -1;
    bool valid = false;
};

EntryInfo read_entry(const Playlist & playlist, int row);
} // namespace lore

class PlaylistTableModel final : public QAbstractTableModel
{
public:
    enum Column
    {
        ColIndex = 0,
        ColTitle,
        ColArtist,
        ColAlbum,
        ColDuration,
        ColCount
    };

    explicit PlaylistTableModel(QObject * parent = nullptr);
    void setPlaylist(const Playlist & playlist);
    Playlist playlist() const { return m_playlist; }
    void setPlaying(bool playing);
    void setColors(const QColor & current, const QColor & nowPlaying,
                   const QColor & currentTint);
    void refreshAll();
    void refreshRow(int row);
    bool matches(int sourceRow, const QStringList & lowerTerms) const;

    int rowCount(const QModelIndex & parent = QModelIndex()) const override;
    int columnCount(const QModelIndex & parent = QModelIndex()) const override;
    QVariant data(const QModelIndex & index, int role) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role) const override;
    Qt::ItemFlags flags(const QModelIndex & index) const override;

private:
    Playlist m_playlist;
    bool m_playing = false;
    QColor m_current, m_nowPlaying, m_currentTint;
    QFont m_bold;
};

class PlaylistFilterProxy final : public QSortFilterProxyModel
{
public:
    explicit PlaylistFilterProxy(PlaylistTableModel * source,
                                 QObject * parent = nullptr);
    void setSearchText(const QString & text);

protected:
    bool filterAcceptsRow(int sourceRow,
                          const QModelIndex & sourceParent) const override;

private:
    PlaylistTableModel * m_source;
    QStringList m_terms;
};

#endif
