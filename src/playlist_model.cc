/*
 * playlist_model.cc - playlist data helpers and Qt models for the Lore interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include "playlist_model.h"

#include <QRegularExpression>

#include <libaudcore/audstrings.h>
#include <libaudcore/objects.h>

namespace lore
{

QString qstr(const String & s)
{
    const char * raw = s;
    return raw ? QString::fromUtf8(raw) : QString();
}

QString format_ms(int64_t ms)
{
    if (ms < 0)
        return QStringLiteral("--:--");
    StringBuf b = str_format_time(ms);
    return QString::fromUtf8((const char *) b);
}

EntryInfo read_entry(const Playlist & playlist, int row)
{
    EntryInfo info;
    if (!playlist.exists() || row < 0 || row >= playlist.n_entries())
        return info;

    Tuple t = playlist.entry_tuple(row, Playlist::NoWait);

    info.title = qstr(t.get_str(Tuple::FormattedTitle));
    if (info.title.isEmpty())
        info.title = qstr(t.get_str(Tuple::Title));
    if (info.title.isEmpty())
        info.title = qstr(t.get_str(Tuple::Basename));
    if (info.title.isEmpty())
    {
        const QString filename = qstr(playlist.entry_filename(row));
        const int slash = filename.lastIndexOf(QLatin1Char('/'));
        info.title = slash >= 0 ? filename.mid(slash + 1) : filename;
    }

    info.rawTitle = qstr(t.get_str(Tuple::Title));
    if (info.rawTitle.isEmpty())
        info.rawTitle = info.title;

    info.artist = qstr(t.get_str(Tuple::Artist));
    info.album = qstr(t.get_str(Tuple::Album));

    info.format = qstr(t.get_str(Tuple::Codec));
    if (info.format.isEmpty())
    {
        const QString suffix = qstr(t.get_str(Tuple::Suffix));
        if (!suffix.isEmpty())
            info.format = suffix.toUpper();
    }

    info.lengthMs = t.get_int(Tuple::Length);
    info.valid = true;
    return info;
}

} // namespace lore

PlaylistTableModel::PlaylistTableModel(QObject * parent) : QAbstractTableModel(parent)
{
    m_bold = QFont();
    m_bold.setBold(true);
}

void PlaylistTableModel::setPlaylist(const Playlist & playlist)
{
    if (m_playlist == playlist)
        return;
    beginResetModel();
    m_playlist = playlist;
    endResetModel();
}

void PlaylistTableModel::setPlaying(bool playing) { m_playing = playing; }

void PlaylistTableModel::setColors(const QColor & current,
                                   const QColor & nowPlaying,
                                   const QColor & currentTint)
{
    m_current = current;
    m_nowPlaying = nowPlaying;
    m_currentTint = currentTint;
}

int PlaylistTableModel::rowCount(const QModelIndex & parent) const
{
    return parent.isValid() ? 0 : m_playlist.n_entries();
}

int PlaylistTableModel::columnCount(const QModelIndex & parent) const
{
    Q_UNUSED(parent);
    return ColCount;
}

QVariant PlaylistTableModel::data(const QModelIndex & index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= rowCount())
        return QVariant();

    const int row = index.row();
    const int col = index.column();
    const lore::EntryInfo e = lore::read_entry(m_playlist, row);

    switch (role)
    {
    case Qt::DisplayRole:
        switch (col)
        {
        case ColIndex:
            return row + 1;
        case ColTitle:
            return e.rawTitle;
        case ColArtist:
            return e.artist;
        case ColAlbum:
            return e.album;
        case ColDuration:
            return e.lengthMs > 0 ? lore::format_ms(e.lengthMs) : QString();
        default:
            return QVariant();
        }
    case Qt::TextAlignmentRole:
        if (col == ColIndex || col == ColDuration)
            return int(Qt::AlignRight | Qt::AlignVCenter);
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    case Qt::FontRole:
        if (row == m_playlist.get_position())
            return m_bold;
        return QVariant();
    case Qt::ForegroundRole:
        if (row == m_playlist.get_position())
            return m_playing ? m_nowPlaying : m_current;
        return QVariant();
    case Qt::BackgroundRole:
        if (row == m_playlist.get_position())
            return m_currentTint;
        return QVariant();
    case Qt::ToolTipRole:
        if (col == ColTitle)
            return e.rawTitle + QStringLiteral(" \u2014 ") + e.artist +
                   QStringLiteral(" \u2014 ") + e.album;
        return QVariant();
    default:
        return QVariant();
    }
}

QVariant PlaylistTableModel::headerData(int section, Qt::Orientation orientation,
                                        int role) const
{
    if (orientation != Qt::Horizontal)
        return QVariant();

    if (role == Qt::TextAlignmentRole)
    {
        if (section == ColIndex || section == ColDuration)
            return int(Qt::AlignRight | Qt::AlignVCenter);
        return int(Qt::AlignLeft | Qt::AlignVCenter);
    }

    if (role != Qt::DisplayRole)
        return QVariant();

    switch (section)
    {
    case ColIndex:
        return QStringLiteral("#");
    case ColTitle:
        return QStringLiteral("Title");
    case ColArtist:
        return QStringLiteral("Artist");
    case ColAlbum:
        return QStringLiteral("Album");
    case ColDuration:
        return QStringLiteral("Duration");
    default:
        return QVariant();
    }
}

Qt::ItemFlags PlaylistTableModel::flags(const QModelIndex & index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;
    return Qt::ItemIsSelectable | Qt::ItemIsEnabled;
}

void PlaylistTableModel::refreshAll()
{
    if (rowCount() > 0)
        emit dataChanged(index(0, 0), index(rowCount() - 1, ColCount - 1));
}

void PlaylistTableModel::refreshRow(int row)
{
    if (row < 0 || row >= rowCount())
        return;
    emit dataChanged(index(row, 0), index(row, ColCount - 1));
}

bool PlaylistTableModel::matches(int sourceRow,
                                 const QStringList & lowerTerms) const
{
    if (lowerTerms.isEmpty())
        return true;

    const lore::EntryInfo e = lore::read_entry(m_playlist, sourceRow);
    const QString title = e.title.toLower();
    const QString artist = e.artist.toLower();
    const QString album = e.album.toLower();

    for (const QString & term : lowerTerms)
    {
        if (!title.contains(term) && !artist.contains(term) &&
            !album.contains(term))
            return false;
    }
    return true;
}

PlaylistFilterProxy::PlaylistFilterProxy(PlaylistTableModel * source,
                                         QObject * parent)
    : QSortFilterProxyModel(parent), m_source(source)
{
    setSourceModel(source);
}

void PlaylistFilterProxy::setSearchText(const QString & text)
{
    QStringList terms = text.split(QRegularExpression(QStringLiteral("\\s+")),
                                   Qt::SkipEmptyParts);
    for (QString & term : terms)
        term = term.toLower();

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    beginFilterChange();
    m_terms = terms;
    endFilterChange(Direction::Rows);
#else
    m_terms = terms;
    invalidateFilter();
#endif
}

bool PlaylistFilterProxy::filterAcceptsRow(int sourceRow,
                                           const QModelIndex & sourceParent) const
{
    Q_UNUSED(sourceParent);
    return m_source && m_source->matches(sourceRow, m_terms);
}
