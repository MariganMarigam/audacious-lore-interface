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
    theme.muted = QColor(QStringLiteral("#8AA3AE"));
    theme.accent = QColor(QStringLiteral("#35E0C8"));
    theme.amber = QColor(QStringLiteral("#F2A65A"));
    theme.coral = QColor(QStringLiteral("#E4573D"));
    theme.copperDeep = QColor(QStringLiteral("#0F6B66"));
    theme.brass = QColor(QStringLiteral("#7FF3E6"));
    theme.teal = QColor(QStringLiteral("#35E0C8"));

    theme.accentHover = theme.accent.lighter(112);
    theme.accentPressed = theme.copperDeep;
    return theme;
}

QString Theme::styleSheet() const
{
    QString css = QStringLiteral(R"(
QMainWindow { background: @abyssTop; }
QWidget { color: @text; }
QLabel { background: transparent; }
QLabel#stationMark { color: @brass; font-size: 9pt; font-weight: bold; }
QLabel#statusLabel { color: @muted; font-size: 9pt; }
QLabel#trackTitle { color: @hero; font-size: 23pt; font-weight: bold; }
QLabel#trackArtist { color: @text; font-size: 14pt; }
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
QToolButton#transportButton:disabled { color: @muted; border-color: @seam; }
QToolButton#transportPrimary {
    min-width: 48px; max-width: 48px; min-height: 48px; max-height: 48px;
    border-radius: 24px; border: none; background: @accent; color: #051014;
}
QToolButton#transportPrimary:hover { background: @accentHover; }
QToolButton#transportPrimary:pressed { background: @accentPressed; }
QToolButton#transportButton:focus, QToolButton#transportPrimary:focus,
QToolButton#volumeButton:focus { border: 2px solid @accent; }
QToolButton#volumeButton {
    min-width: 32px; max-width: 32px; min-height: 32px; max-height: 32px;
    border-radius: 16px; border: 1px solid @seam; background: transparent;
}
QToolButton#volumeButton:hover { border-color: @accent; }
QSlider#seekSlider::groove:horizontal { height: 4px; background: @hull; border-radius: 2px; }
QSlider#seekSlider::sub-page:horizontal { background: @accent; border-radius: 2px; }
QSlider#seekSlider::add-page:horizontal { background: @hull; border-radius: 2px; }
QSlider#seekSlider::handle:horizontal {
    width: 12px; height: 12px; margin: -4px 0;
    border-radius: 6px; background: @hero; border: 2px solid @accent;
}
QSlider#seekSlider:disabled::sub-page:horizontal { background: @seam; }
QSlider#seekSlider:disabled::handle:horizontal { background: @seam; border-color: @seam; }
QSlider#volumeSlider::groove:horizontal { height: 3px; background: @hull; border-radius: 2px; }
QSlider#volumeSlider::sub-page:horizontal { background: @accent; border-radius: 2px; }
QSlider#volumeSlider::handle:horizontal {
    width: 10px; height: 10px; margin: -4px 0;
    border-radius: 5px; background: @hero; border: 2px solid @accent;
}
QToolTip { background: @abyssBottom; color: @text; border: 1px solid @seam; }
QToolButton#logButton { min-width:48px; max-width:48px; min-height:22px; max-height:22px;
    border-radius:11px; border:1px solid @seam; color:@muted; font-size:8pt; font-weight:bold;
    background:transparent; }
QToolButton#logButton:hover { border-color:@accent; color:@text; }
QToolButton#logButton:checked { background:@accent; color:#051014; border-color:@accent; }
QToolButton#logButton:focus { border:2px solid @accent; }
QToolButton#transportToggle {
    min-width:32px; max-width:32px; min-height:32px; max-height:32px;
    border-radius:16px; border:1px solid @seam; background:rgba(255,255,255,10);
    color:@muted; font-size:7pt; font-weight:bold;
}
QToolButton#transportToggle:hover { border-color:@accent; color:@text; }
QToolButton#transportToggle:checked { background:@accent; color:#051014; border-color:@accent; }
QToolButton#transportToggle:focus { border:2px solid @accent; }
QToolButton#logAction {
    min-height:22px; border-radius:11px; border:1px solid @seam;
    background:transparent; color:@muted; font-size:8pt; font-weight:bold; padding:0 10px;
}
QToolButton#logAction:hover { border-color:@accent; color:@text; }
QToolButton#logAction:pressed { background:@copperDeep; color:@hero; }
QToolButton#logAction:focus { border:2px solid @accent; }
QWidget#watchLog { background:@abyssBottom; border-top:1px solid @seam; }
QLabel#watchLogTitle { color:@brass; font-size:8pt; font-weight:bold; }
QLabel#logCount, QLabel#logDuration, QLabel#logFormat, QLabel#logSeparator,
QLabel#logEmpty { color:@muted; font-size:8pt; }
QLineEdit#searchField { background:@abyssTop; border:1px solid @seam; border-radius:9px;
    padding:2px 8px; color:@text; selection-background-color:@copperDeep; }
QLineEdit#searchField:focus { border:1px solid @accent; }
QTabBar#playlistTabs::tab { background:transparent; color:@muted; padding:3px 12px;
    border-bottom:2px solid transparent; }
QTabBar#playlistTabs::tab:selected { color:@text; border-bottom:2px solid @accent; }
QTabBar#playlistTabs::tab:hover { color:@text; }
QTableView#playlistTable { background:@abyssBottom; alternate-background-color:@hull;
    gridline-color:@seam; border:none; selection-background-color:@copperDeep;
    selection-color:@hero; }
QHeaderView#playlistHeader::section { background:@hull; color:@muted; border:none;
    border-bottom:1px solid @seam; padding:3px 6px; }
QDockWidget#watchLogDock { color:@text; }
QDockWidget#watchLogDock::title { background:@hull; color:@brass; border:none;
    border-bottom:1px solid @seam; padding:2px 8px; text-align:left; }
QDockWidget#watchLogDock::close-button, QDockWidget#watchLogDock::float-button {
    background:transparent; border:none; }
QToolButton#systemButton {
    min-width:76px; max-width:76px; min-height:22px; max-height:22px;
    border-radius:11px; border:1px solid @seam; color:@brass;
    font-size:8pt; font-weight:bold; letter-spacing:1px; background:transparent;
}
QToolButton#systemButton:hover { border-color:@accent; color:@hero; }
QToolButton#systemButton:pressed, QToolButton#systemButton:checked {
    background:@copperDeep; color:@hero; border-color:@copperDeep;
}
QToolButton#systemButton::menu-indicator { image:none; }

QMenu { background:@abyssBottom; border:1px solid @seam; padding:4px; }
QMenu::item { background:transparent; color:@text; padding:5px 28px 5px 22px; }
QMenu::item:selected { background:@copperDeep; color:@hero; }
QMenu::item:disabled { color:@muted; }
QMenu::separator { height:1px; background:@seam; margin:4px 10px; }
QMenu::icon { left:6px; }
QMenu::indicator { width:10px; height:10px; left:6px; }
QMenu::indicator:unchecked { background:transparent; border:1px solid @seam; border-radius:2px; }
QMenu::indicator:checked { background:@accent; border:1px solid @accent; border-radius:2px; }

QDockWidget { background:@abyssBottom; color:@text; }
QDockWidget::title {
    background:@hull; color:@brass; border:none; border-bottom:1px solid @seam;
    padding:2px 8px; text-align:left;
}
QDockWidget::close-button, QDockWidget::float-button {
    background:transparent; border:none;
}
)");

    css.replace(QStringLiteral("@accentHover"), accentHover.name());
    css.replace(QStringLiteral("@accentPressed"), accentPressed.name());
    css.replace(QStringLiteral("@copperDeep"), copperDeep.name());
    css.replace(QStringLiteral("@accent"), accent.name());
    css.replace(QStringLiteral("@abyssTop"), abyssTop.name());
    css.replace(QStringLiteral("@abyssBottom"), abyssBottom.name());
    css.replace(QStringLiteral("@text"), text.name());
    css.replace(QStringLiteral("@muted"), muted.name());
    css.replace(QStringLiteral("@seam"), seam.name());
    css.replace(QStringLiteral("@hull"), hull.name());
    css.replace(QStringLiteral("@hero"), hero.name());
    css.replace(QStringLiteral("@brass"), brass.name());
    css.replace(QStringLiteral("@teal"), teal.name());
    css.replace(QStringLiteral("@amber"), amber.name());

    return css;
}
