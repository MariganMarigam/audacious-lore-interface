# Audacious Lore Interface

A lightweight, lore-driven Qt interface plugin for Audacious. The first theme is **Deep-Sea Station**: the player becomes a hydrophone console on the abyssal research station *Leviathan*.

## Screenshots

| Main window | SYSTEM menu |
|---|---|
| <img src="docs/images/lore-interface.png" alt="Lore Interface" width="380"> | <img src="docs/images/lore-interface-system.png" alt="SYSTEM menu" width="380"> |

## Features

- Resizable station shell: 760x340 default, 550x300 minimum.
- Transport, seek, volume, mute, repeat and shuffle.
- Watch Log playlist dock: tabs, search, current-track auto-focus, new/rename/delete/add/remove/save.
- Radial spectrum in the sonar; waveform and album art in the porthole.
- Blurred album-art backdrop and marquee track labels.
- Stock Audacious dialogs: Settings, Equalizer, File, Jump to Song, About, Plugins.
- Neon/abyss palette, system font and icon theme.
- Safe on ABI changes: the plugin is skipped and Audacious falls back to the stock Qt UI.

## Compatibility

| Plugin | Audacious | ABI | Qt | Ubuntu |
|---|---|---|---|---|
| 0.1.x | 4.5.1 | 48 | 6.10 | 26.04 |

The plugin is an out-of-tree `IfacePlugin`. It replaces only the main window. The Audacious core, playlists, equalizer, effects, visualization plugins, MPRIS, hotkeys and tray plugins keep working.

## Install

Download the `.deb` from the latest release and install it:

```bash
sudo apt install ./audacious-lore-interface_0.1.0_amd64.deb
```

Or use the installer:

```bash
curl -fsSL https://raw.githubusercontent.com/MariganMarigam/audacious-lore-interface/main/scripts/install.sh | sudo bash
```

Then open Audacious and select:

```
Settings -> Appearance -> Interface -> Lore Interface
```

## Update

```bash
curl -fsSL https://raw.githubusercontent.com/MariganMarigam/audacious-lore-interface/main/scripts/update.sh | sudo bash
```

The updater finds the newest release built for the **Audacious series installed on your system**. It does not rebuild the plugin. If no release matches your Audacious version yet, it stops with instructions.

In that case rebuild locally against the installed headers:

```bash
git clone https://github.com/MariganMarigam/audacious-lore-interface.git
cd audacious-lore-interface
./scripts/rebuild.sh
```

`rebuild.sh` requires `audacious-dev`, `build-essential`, `pkg-config` and `qt6-base-dev`. It compiles `build/loreui.so` and installs it into the Audacious plugin directory.

If an Audacious update changes the plugin ABI, the old plugin is skipped and Audacious falls back to the stock Qt UI. No crash. Use `update.sh` or `rebuild.sh` to get a compatible build.

## Uninstall

```bash
sudo apt remove audacious-lore-interface
```

The plugin does not patch Audacious. Uninstalling one package restores the stock interface.

## Build from source

Requirements: Ubuntu 26.04 or newer, `g++`, `pkg-config`, `qt6-base-dev`, `audacious-dev`, `dpkg-dev`.

```bash
./scripts/build-local.sh          # builds build/loreui.so
VERSION=0.1.0 ./scripts/build-deb.sh
```

During local development the script can use the extracted 4.5.1 headers under `.research-cache/debs/x`. CI uses the system `audacious-dev`.

## Repository layout

```
src/                 plugin sources
scripts/             build, install, update, rebuild, uninstall
docs/                concept, feasibility, release process
build/               local build output (gitignored)
```

## Update policy

- Plugin versions are semantic. Each release states the supported Audacious version and ABI.
- The `.deb` has no upper bound on Audacious, so a system update is never blocked.
- A mismatch is safe: Audacious refuses the plugin and uses the stock Qt UI.
- `update.sh` installs the newest published build for your Audacious series. It does not rebuild.
- `rebuild.sh` compiles locally for the installed Audacious when no matching release exists.
- A fully automatic apt repository is a later step; see `docs/RELEASE.md`.

## License

Code is MIT. Artwork is CC-BY-4.0. Bundled fonts are SIL OFL 1.1. Audacious itself is BSD-2-Clause.
