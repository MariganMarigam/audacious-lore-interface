# Audacious Lore Interface

A lightweight, lore-driven Qt interface plugin for Audacious.

The first theme is **Deep-Sea Station**: the player becomes a hydrophone console on the abyssal research station *Leviathan*. Tracks are signals, the playlist is a watch log, the spectrum is a sonar, and the album art sits behind a porthole.

## Status

Pre-alpha. Feasibility and design are done. The build spike is next. There is no usable plugin yet.

## Why a plugin

- The stock Qt UI has no theme API. It ships two themes, Native and Dark, both compiled into the binary.
- Winamp skins are pixel-fixed at 275x116, drop alpha, and cannot adapt to system fonts.
- This project is an out-of-tree `IfacePlugin`. It runs in-process, stays small, follows the system palette, font and icon theme, and gives full layout freedom.

## Targets

| Item | Target |
|---|---|
| Player | Audacious 4.5.1 (Ubuntu 26.04) |
| Plugin ABI | 48 |
| Toolkit | Qt 6.10 Widgets, C++17 |
| Session | Wayland first, X11 compatible |
| UI language | English, Cyrillic metadata supported |
| Weight | Under 1 MB total |

## Layout

- Main window around 1100x340.
- Porthole album art, sonar spectrum, ballast volume.
- Separate playlist window that moves with the main window.

## Install

Planned: a `.deb` that installs `loreui.so` into the Audacious plugin directory and appears in Settings, Appearance, Interface. Details in `docs/install-and-updates.md`.

## Documentation

- `docs/concept.ru.md`: art direction, lore and plan.
- `docs/feasibility.md`: technical feasibility brief.
- `docs/install-and-updates.md`: install, update and compatibility strategy.

## License

Code is MIT. Artwork is CC-BY-4.0. Bundled fonts are SIL OFL 1.1. Audacious itself is BSD-2-Clause.
