/*
 * theme.cc - color tokens and style sheet for the Lore interface
 * Copyright 2026 MariganMarigam and contributors
 * SPDX-License-Identifier: MIT
 */

#include "theme.h"

#include <QApplication>
#include <QPalette>

Theme Theme::fromSystem()
{
    Theme theme;
    theme.abyssTop = QColor(QStringLiteral("#05080C"));
    theme.abyssBottom = QColor(QStringLiteral("#0A1118"));
    theme.hull = QColor(QStringLiteral("#101A22"));
    theme.seam = QColor(QStringLiteral("#2A3D47"));
    theme.text = QColor(QStringLiteral("#C7D6DD"));
    theme.hero = QColor(QStringLiteral("#EAF6F7"));
    theme.muted = QColor(QStringLiteral("#6E8792"));
    theme.accent = QColor(QStringLiteral("#35E0C8"));
    theme.amber = QColor(QStringLiteral("#F2A65A"));
    theme.coral = QColor(QStringLiteral("#E45A3D"));

    const QColor highlight = qApp->palette().color(QPalette::Highlight);
    if (highlight.hslHue() >= 150 && highlight.hslHue() <= 210 &&
        highlight.hslSaturation() >= 60)
    {
        theme.accent = highlight;
    }

    theme.accentHover = theme.accent.lighter(115);
    theme.accentPressed = theme.accent.darker(115);
    return theme;
}

QString Theme::styleSheet() const
{
    QString css = QStringLiteral(R"(
QMainWindow { background: @abyssTop; }
QWidget { color: @text; }
QLabel { background: transparent; }
QLabel#stationMark { color: @accent; font-size: 9pt; font-weight: bold; }
QLabel#statusLabel { color: @muted; font-size: 9pt; }
QLabel#trackTitle { color: #EAF6F7; font-size: 20pt; font-weight: bold; }
QLabel#trackArtist { color: #9FB6BE; font-size: 11pt; }
QLabel#trackAlbum { color: @muted; font-size: 9pt; }
QLabel#timeLabel { color: @muted; font-size: 9pt; }
QLabel#deckLabel { color: @muted; font-size: 8pt; }
QLabel#volumeLabel { color: @muted; font-size: 9pt; }
QToolButton#transportButton {
    min-width: 36px; max-width: 36px; min-height: 36px; max-height: 36px;
    border-radius: 18px; border: 1px solid @seam;
    background: rgba(255, 255, 255, 10);
}
QToolButton#transportButton:hover { border-color: @accent; background: rgba(53, 224, 200, 31); }
QToolButton#transportButton:pressed { background: rgba(53, 224, 200, 61); }
QToolButton#transportButton:disabled { color: #4A5A63; border-color: #1B2A33; }
QToolButton#transportPrimary {
    min-width: 48px; max-width: 48px; min-height: 48px; max-height: 48px;
    border-radius: 24px; border: none; background: @accent; color: #051014;
}
QToolButton#transportPrimary:hover { background: @accentHover; }
QToolButton#transportPrimary:pressed { background: @accentPressed; }
QToolButton#transportButton:focus, QToolButton#transportPrimary:focus,
QToolButton#volumeButton:focus { border: 2px solid @amber; }
QToolButton#volumeButton {
    min-width: 32px; max-width: 32px; min-height: 32px; max-height: 32px;
    border-radius: 16px; border: 1px solid @seam; background: transparent;
}
QToolButton#volumeButton:hover { border-color: @accent; }
QSlider#seekSlider::groove:horizontal { height: 4px; background: #16242C; border-radius: 2px; }
QSlider#seekSlider::sub-page:horizontal { background: @accent; border-radius: 2px; }
QSlider#seekSlider::add-page:horizontal { background: #16242C; border-radius: 2px; }
QSlider#seekSlider::handle:horizontal {
    width: 12px; height: 12px; margin: -4px 0;
    border-radius: 6px; background: #EAF6F7; border: 2px solid @accent;
}
QSlider#seekSlider:disabled::sub-page:horizontal { background: @seam; }
QSlider#seekSlider:disabled::handle:horizontal { background: @seam; border-color: @seam; }
QSlider#volumeSlider::groove:horizontal { height: 3px; background: #16242C; border-radius: 2px; }
QSlider#volumeSlider::sub-page:horizontal { background: @accent; border-radius: 2px; }
QSlider#volumeSlider::handle:horizontal {
    width: 10px; height: 10px; margin: -4px 0;
    border-radius: 5px; background: #EAF6F7; border: 2px solid @accent;
}
QToolTip { background: @abyssBottom; color: @text; border: 1px solid @seam; }
)");

    css.replace(QStringLiteral("@accentHover"), accentHover.name());
    css.replace(QStringLiteral("@accentPressed"), accentPressed.name());
    css.replace(QStringLiteral("@accent"), accent.name());
    css.replace(QStringLiteral("@abyssTop"), abyssTop.name());
    css.replace(QStringLiteral("@abyssBottom"), abyssBottom.name());
    css.replace(QStringLiteral("@text"), text.name());
    css.replace(QStringLiteral("@muted"), muted.name());
    css.replace(QStringLiteral("@seam"), seam.name());
    css.replace(QStringLiteral("@hull"), hull.name());
    css.replace(QStringLiteral("@amber"), amber.name());

    return css;
}
