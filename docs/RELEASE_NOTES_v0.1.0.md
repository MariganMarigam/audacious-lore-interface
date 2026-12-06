# v0.1.0 - Deep-Sea Station

First public release of **Audacious Lore Interface**, a lightweight Qt interface plugin that turns Audacious into a deep-sea station console.

<img src="https://raw.githubusercontent.com/MariganMarigam/audacious-lore-interface/main/docs/images/lore-interface.png" alt="Lore Interface" width="664">

## Compatibility

- Audacious **4.5.1** (Ubuntu 26.04)
- Plugin ABI **48**
- Qt **6.10**
- Wayland first, X11 compatible

## Highlights

- Resizable station shell, 760x340 default, 550x300 minimum.
- Transport, seek, volume, mute, repeat and shuffle.
- Watch Log playlist dock with tabs, search, auto-focus and playlist actions.
- Full-circle sonar spectrum, porthole waveform and album art.
- Blurred album-art backdrop, marquee labels, status icons.
- Stock Audacious dialogs: Settings, Equalizer, File, Jump to Song, About, Plugins.
- Neon/abyss palette, system font and icon theme.

## Screenshots

<img src="https://raw.githubusercontent.com/MariganMarigam/audacious-lore-interface/main/docs/images/lore-interface-system.png" alt="SYSTEM menu" width="551">

## Install

```bash
sudo apt install ./audacious-lore-interface_0.1.0_amd64.deb
```

Then open Audacious:

```
Settings -> Appearance -> Interface -> Lore Interface
```

Or use the installer from the repository:

```bash
curl -fsSL https://raw.githubusercontent.com/MariganMarigam/audacious-lore-interface/main/scripts/install.sh | sudo bash
```

## Update

```bash
curl -fsSL https://raw.githubusercontent.com/MariganMarigam/audacious-lore-interface/main/scripts/update.sh | sudo bash
```

## Notes

- The plugin replaces only the main window. The Audacious core, playlists, equalizer, effects, visualization plugins, MPRIS, hotkeys and tray plugins keep working.
- If a future Audacious release changes the plugin ABI, the old plugin is skipped and Audacious falls back to the stock Qt UI. Install a new plugin build for the new ABI.
- Uninstall with `sudo apt remove audacious-lore-interface`.

## Assets

- `audacious-lore-interface_0.1.0_amd64.deb`
- `loreui.so`
- `compat.json`
- `sha256sums.txt`
