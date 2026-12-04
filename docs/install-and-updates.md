# Install and update strategy

## The constraint

Audacious loads interface plugins only from fixed system directories. There is no per-user plugin directory and no environment override. An interface plugin is one shared object in:

```
<prefix>/lib/<multiarch>/audacious/General/
```

On Ubuntu 26.04 that is:

```
/usr/lib/x86_64-linux-gnu/audacious/General/
```

So the simplest, most predictable install is a system package. Root is used once, and updates stay a single command.

## Target

| Item | Value |
|---|---|
| OS | Ubuntu 26.04.1 LTS |
| Audacious | 4.5.1 (Ubuntu package) |
| Plugin ABI | 48 |
| Qt | 6.10.2 |
| Session | Wayland (KDE) |
| Plugin dir | `/usr/lib/x86_64-linux-gnu/audacious/General/` |

## Recommended path: Debian package

The package is named `audacious-lore-interface`.

Contents:

```
/usr/lib/x86_64-linux-gnu/audacious/General/loreui.so
/usr/share/doc/audacious-lore-interface/README.md
/usr/share/doc/audacious-lore-interface/COMPATIBILITY.md
/usr/share/doc/audacious-lore-interface/copyright
```

Dependencies are computed with `dpkg-shlibdeps` and include `audacious (>= 4.5.1)`, `libaudqt3`, `libqt6widgets6`, `libc6`, `libstdc++6`. There is deliberately **no upper bound** on the Audacious version, so a future Audacious upgrade is never blocked by the plugin package.

Install:

```bash
sudo apt install ./audacious-lore-interface_0.1.0_amd64.deb
```

Activate:

```
Audacious -> Settings -> Appearance -> Interface -> Lore Interface
```

Update:

```bash
sudo apt install ./audacious-lore-interface_0.1.1_amd64.deb
```

Remove:

```bash
sudo apt remove audacious-lore-interface
```

## From source

`scripts/install.sh`:

1. Verifies `audacious` and `audacious-dev` are present.
2. Installs missing build dependencies with `sudo apt-get install -y audacious-dev meson ninja-build`.
3. Runs `meson setup build --buildtype=release` and `ninja -C build`.
4. Installs the plugin with `sudo install -Dm644 build/loreui.so .../General/loreui.so`.
5. Prints the activation steps.

`scripts/uninstall.sh` removes the single `.so` file.

## Handling Audacious upgrades

Audacious 4.5.1 uses plugin ABI 48.

If a future Audacious update changes the ABI, the old plugin is skipped. Audacious then probes the remaining interface plugins and falls back to the stock Qt UI. This is implemented in `start_required()` in `libaudcore/plugin-init.cc`: if the selected interface fails to start, it tries other interfaces. The player does not crash and does not brick.

After such an update:

1. Download the release built for the new ABI.
2. `sudo apt install ./audacious-lore-interface_<new>_amd64.deb`.
3. Activate Lore Interface again if needed.

`scripts/update.sh` automates this:

- reads the installed Audacious version and ABI,
- queries the GitHub Releases API for the matching asset,
- verifies `sha256sums`,
- installs the `.deb` with `apt`.

If no matching asset exists, it prints the exact build command instead of guessing.

## Versioning and releases

The plugin uses semantic versioning. Every release states:

- plugin version,
- supported Audacious version,
- plugin ABI,
- Qt version,
- architecture.

Release assets:

```
audacious-lore-interface_<ver>_amd64.deb
loreui.so
compat.json
sha256sums.txt
```

`compat.json` is machine-readable so `update.sh` can pick the right asset.

CI builds on a matrix of Ubuntu releases and Audacious versions. A release is cut only after the build passes on the target Ubuntu.

## Optional: apt repository

Not needed for version 0. If seamless `apt upgrade` is wanted later, a small apt repository can be published on GitHub Pages:

```
deb [trusted=yes] https://<user>.github.io/audacious-lore-interface/ ./
```

Then `apt upgrade` handles plugin updates. This is a later optimization, not a requirement.

## Deliberately avoided

- Patching or forking Audacious.
- Per-user plugin hacks, because upstream does not support them.
- Bundling Qt or other shared libraries.
- Rebuilding automatically on every player update, which is fragile.

## Compatibility matrix

| Plugin | Audacious | ABI | Qt | Ubuntu |
|---|---|---|---|---|
| 0.1.x | 4.5.1 | 48 | 6.10 | 26.04 |

## Activation and recovery

Activate the interface in Settings, Appearance, Interface.

If the plugin cannot start, Audacious falls back to the stock Qt UI automatically. To recover manually, remove the `.so` and restart, or select Qt Interface again. User settings and geometry live in the Audacious config and are not affected by plugin removal.
