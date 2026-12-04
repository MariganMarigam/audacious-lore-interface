# Audacious Skinning / Custom Qt Shell — Feasibility Brief

**Date:** 2026-12-04
**Author:** @scout
**Scope:** Audacious 4.6.2 (latest stable) + master 4.7-devel, Linux
**Evidence base (local clones, verified at tags):**
- `audacious-plugins` @ `audacious-plugins-4.6.2` (commit `419f26c`, 2026-10-19)
- `audacious` @ `audacious-4.6.2` (commit `929e89d`)
- `audacious-plugins_4.6.1-2_amd64.deb` + `audacious-plugins-data_4.6.1-2_all.deb` + `audacious-dev_4.6.1-3_amd64.deb`
- Local reference file `task/Black Glass v3.1 (by San4o).acs3`

All paths below are relative to the repo root unless prefixed with `audacious/` or `audacious-plugins/`.
Line numbers were re-checked on the tagged 4.6.2 trees, not remembered.

---

## 0. Verdict (one paragraph)

Audacious **cannot be themed into a new shell by a config file**. The Qt UI has exactly two built-in themes (`Native`/`Dark`) implemented as a **compiled-in C++ stylesheet string**; there is **no QSS loader, no theme env var, no theme API**. Winamp skinning exists, but as a **separate, mutually-exclusive interface plugin** (`skins-qt`), not as a mode of `qtui`, and it is **275×116 pixel-fixed** with alpha discarded.

The best fit for "unusual, lore-heavy, 2× wide, adaptive, lightweight, still Audacious" is **Option E: an out-of-tree Qt interface plugin** (`IfacePlugin` + `libaudqt`), installed beside `qtui`. It runs in-process (no second app), inherits system Qt font/palette/icon themes, gives full layout freedom, and needs no fork of upstream (rebuild per release; ABI 49).

**Fallback / immediate visual proof:** **Option A** — a custom wide Winamp-2 `.wsz` rendered by the already-shipped `skins-qt` plugin, exploiting Audacious's `skin.hints` (`mainwinwidth`, per-widget X/Y) and optional `double_size`. Zero code, but pixel art only, no translucency, Latin bitmap font by default.

---

## 1. Answers to the three high-priority checks (do these first)

### 1.1 Does `qtui` read any QSS file / env var / config key?

**No QSS file, no env var. One config key pair only.**

| What | Evidence | Result |
|---|---|---|
| QSS/stylesheet files in either repo | `find audacious audacious-plugins -name '*.qss' -o -name '*.css'` → **0 hits** | none shipped |
| QSS file loading code | `grep -rn '\.qss' audacious/src audacious-plugins/src` → **0 hits** | no loader |
| Env vars (`QT_STYLE_OVERRIDE`, `QT_QPA_PLATFORMTHEME`, `qt5ct`, `qt6ct`) referenced by Audacious | `grep -rn ...` → **0 hits** | Audacious does not read them; Qt itself does |
| Theme config key | `audacious/src/libaudqt/audqt.cc:170-171` — `if (!strcmp(aud_get_str("audqt", "theme"), "dark")) enable_dark_theme();` | only `"dark"` is special; anything else = native |
| Theme dropdown | `audacious/src/libaudqt/prefs-window-qt.cc:237-238` — `ComboItem(N_("Native"), "")`, `ComboItem(N_("Dark"), "dark")` | exactly 2 options |
| The "Dark" stylesheet | `audacious/src/libaudqt/dark-theme.cc:35` — `static const char * dark_css = "QToolTip {...}"` (a ~150-line C string literal, baked into the binary) | not user-replaceable |
| How it is applied | `audacious/src/libaudqt/dark-theme.cc:180-186` — `QApplication::setStyle(new DarkStyle()); ... qApp->setStyleSheet(dark_css + css);` | appends to any existing app stylesheet |
| Dark style base | `audacious/src/libaudqt/dark-theme.cc:87-90` — `class DarkStyle : public QProxyStyle`, ctor `QProxyStyle("fusion")` | forces Fusion **only** in Dark mode |
| Icon theme key | `audacious/src/libaudqt/audqt.cc:56` default `audacious-flat-dark`; `:80-108` `set_icon_theme()`; prefs `:248-253` (`Native`, `Flat`, `Flat (dark)`) | icon theming only |
| Inline one-off CSS in qtui | `audacious-plugins/src/qtui/tool_bar.cc:37`, `main_window.cc:122`, `status_bar.cc:33/51/121`, `playlist_header.cc:336-338` | cosmetic, hard-coded |

**Decision-changing nuance:** because **Native mode never calls `setStyle()`**, the application still inherits whatever **Qt platform theme / QStyle plugin** the host provides. Therefore *style-only* theming without forking is possible through Qt's own machinery:
- `QT_QPA_PLATFORMTHEME=qt6ct` with `[Interface] stylesheets=...` (qt6ct README documents `~/.config/qt6ct/qss`, `~/.local/share/qt6ct/qss`, `/usr/share/qt6ct/qss`; Arch forum users confirm the Style Sheets tab applies QSS — sources in §10). This injects **raw QSS into every Qt6 app**, not just Audacious.
- or `QT_STYLE_OVERRIDE=kvantum` (Kvantum QStyle, SVG themes, optional translucency).
- Caveat: selecting Audacious's **Dark** theme installs its own `QProxyStyle` + app stylesheet, which can fight or overwrite the external QSS. Use **Native** for external theming.
- Caveat: this styles widgets; it **cannot change layout/composition**, so it does not deliver an "unusual 2×-wide shell" by itself.

**This was not executed against Audacious** (no GUI session in this environment) → mark `UNVERIFIED (runtime)`, but the code path (Native = no `setStyle`) is verified.

### 1.2 Is Winamp-skin support in `qtui`, or in a separate plugin?

**Separate interface plugin. `qtui` contains zero skin code.**

| Interface plugin | Source | Toolkit | Verification |
|---|---|---|---|
| Qt Interface | `audacious-plugins/src/qtui/qtui.cc:35-41` | Qt | default on Linux |
| Winamp Classic Interface (Qt) | `audacious-plugins/src/skins-qt/plugin.cc:60-68` (name at `:64`) | Qt (`PluginQtOnly`) | **new-ish, feature-parity with GTK in 4.6.2** |
| Winamp Classic Interface (GTK) | `audacious-plugins/src/skins/plugin.cc:51-56` | GTK (`PluginGLibOnly`) | legacy |

- Interface plugins are **single-instance** (`is_single=true` for `"interface"` at `audacious/src/libaudcore/plugin-init.cc:92`), so `qtui`, `skins-qt`, `skins` and `gtkui` are **mutually exclusive** — you run one at a time, not alongside.
- Switching is live, no restart: `audacious/src/libaudqt/prefs-window-qt.cc:551-563` calls `aud_plugin_enable(aud_plugin_list(PluginType::Iface)[...], true)`.
- `qtui` is the default because `use_qt` defaults to `TRUE` (`audacious/src/libaudcore/config.cc:45`) and the official download page states Qt 6 is the default toolkit (source in §10).

### 1.3 Do Debian / Arch / Fedora ship the `skins` plugin, and can it run alongside qtui?

**All three ship both `skins-qt.so` and `skins.so` (and `qtui.so`). They cannot run alongside `qtui`; they replace it as the active interface.**

| Distro | Package / version | Files verified | Notes |
|---|---|---|---|
| Debian | `audacious-plugins 4.6.1-2` (amd64, archive pool; downloaded 2026-12-04) | `General/qtui.so` 293,056 B; `General/skins-qt.so` 322,512 B; `General/skins.so` 241,112 B; `General/gtkui.so` 145,592 B; `General/mpris2.so` 88,168 B | `Depends: ... libqt6core6t64 (>= 6.11.2) ... libgtk-3-0t64 ...` → Qt6 + GTK3 both present |
| Debian data | `audacious-plugins-data 4.6.1-2` (804 KB .deb) | 10 skins under `/usr/share/audacious/Skins/` (Classic, Classic1.3, Debian, Default, Glare, Ivory, Osmosis, Refugee, TinyPlayer, Winamp2.9) | skins are data, not plugin |
| Arch | `audacious-plugins 4.6.2-2` (extra) | file list includes `qtui.so`, `skins-qt.so`, `skins.so`, `gtkui.so`; deps include `qt6-base`, `gtk3` | installed size 7.8 MB, package 1.8 MB |
| Fedora | rawhide `audacious-plugins 4.6.1-1.fc45`; F43 `4.5.1-1` | file lists include `qtui.so`, `skins-qt.so`, `skins.so`, `gtkui.so`; deps `qt6-qtbase`, `gtk3` | EPEL 8 4.4.2 also has all four |

"Alongside" only in the sense that the `.so` files coexist on disk; at runtime exactly one interface is active. To use a Winamp skin the user selects **Winamp Classic Interface** in Settings → Appearance (live switch). On Wayland it forces Xwayland (`audacious-plugins/src/skins-qt/view.cc:61-90`, `plugin.cc:177-183`).

---

## 2. Q1 — Audacious UI architecture (current)

- Default Linux UI: **Qt UI** (`use_qt=TRUE`; download page: "uses the Qt 6 toolkit by default, with GTK 3 ... as a fallback").
- Build options (defaults): `gtk=true`, `qt=true`, `qt5=false` (⇒ Qt6), `gtkui=true`, `qtui=true`, `skins=true` — `audacious-plugins/meson_options.txt:2,6,8,13,15,17`.
- Build routing: `skins-data` only when a GUI exists (`src/meson.build:115`), `qtui` (`:163`), `skins-qt` (`:171`), `gtkui` (`:219`), GTK `skins` (`:247`).
- Qt requirement: `>= 6.0` unless `-Dqt5=true` (`audacious-plugins/meson.build:61-72`); C++17 (`:5`).
- README confirms the product line: "GTK interface / Qt interface / Winamp interface, including support for Winamp 2 skins" (`audacious-plugins/README.md:15-18`).
- Release facts: 4.6.2 published **2026-10-19** (GitHub Releases API + official download page). 4.6.2 changelog: "Achieve feature parity for the Qt Winamp interface compared to GTK; show advanced skin selector; allow dropping skin files on main window". Master is `4.7-devel`.

**Skin format support (definitive):** `.wsz` and `.zip` (and `.tar/.tar.gz/.tgz/.tar.bz2/.bz2` archives) — `audacious-plugins/src/skins-qt/skins_util.cc:126-134`; drop/install suffix check at `src/skins-qt/main.cc:591-592`. **No `.wal` / Winamp 3–5 modern / Wasabi support anywhere** (no `wasabi`, `.wal` matches in `src/`; README says "Winamp 2 skins").

---

## 3. Q2 — Qt UI skinnability (detail)

**There is no official theme API.** The public extension point is the **interface plugin API**, not theming.

- `IfacePlugin` pure-virtual surface: `audacious/src/libaudcore/plugin.h:519-535` (`show`, `run`, `quit`, about/filebrowser/jump-to-song/prefs hooks, plugin-menu hooks); `QtIfacePlugin` convenience base implements those with libaudqt dialogs: `audacious/src/libaudqt/iface.h:31-60`.
- Plugin ABI: `_AUD_PLUGIN_VERSION = 49` (4.6.1/4.6.2) — `audacious/src/libaudcore/plugin.h:50-51`.
- Plugins are loaded only from `AudPath::PluginDir` + fixed subdirs (`General`, etc.): `audacious/src/libaudcore/plugin-load.cc:35-37,161-163`; `runtime.cc:188`. **There is no per-user plugin directory and no env override.**
- So a custom Qt interface is a `.so` dropped into `<prefix>/lib[/64]/audacious/General/` (root on distro installs) or a self-built Audacious under `~/.local`.
- Current Qt UI is a resizable `QMainWindow`, default **768×480** (`audacious-plugins/src/qtui/settings.cc:32-33`), geometry persisted via `QSettings("QtUi")` and fallback `qtui/player_width|height` (`src/qtui/main_window.cc:293-305`). Icons come from the system theme (`QIcon::fromTheme`, e.g. `main_window.cc:120,349-355`; `tool_bar.cc:48-50`), so it is already adaptive to host icon themes/fonts.
- Realistic theming without forking = Qt platform style (qt6ct QSS / Kvantum) + palette; realistic **shell** change = new `IfacePlugin` (Option E).

---

## 4. Q3 — Winamp `.wsz` path (authoring + hard limits)

### 4.1 What `skins-qt` actually loads

| Aspect | Fact | Evidence |
|---|---|---|
| Container | `.wsz`, `.zip`, plus tar/tgz/tbz2 | `skins_util.cc:126-134` |
| Extraction | shells out to `unzip` / `tar` / `bzip2`, unpacks to a temp dir, deletes it after load | `skins_util.cc:165-195`; `skin.cc:254-255` |
| Image formats | `.bmp`, `.png`, `.xpm`, case-insensitive | `skins_util.cc:86-98` |
| Pixmap set | main, cbuttons, titlebar, shufrep, text, volume, balance, monoster, playpaus, nums_ex/numbers, posbar, pledit, eqmain, eq_ex (eq_ex optional) | `skin.cc:44-58,204-215` |
| Extra files | `skin.hints`, `pledit.txt`, `viscolor.txt`, `region.txt` | `skin-ini.cc:131-136,260-280`; `skin.cc:160-164` |
| Alpha | **discarded**: every image converted to `QImage::Format_RGB32` | `skin.cc:106-109` |
| Translucency | only binary window shape from `region.txt` masks | `skin-ini.cc:260-280`; `view.cc:330-334` |

### 4.2 Geometry and scaling (the hard limits)

- Classic default: **275×116** main window — `audacious-plugins/src/skins-qt/skin.h:157-158`, `main.h:27-28`.
- The **main** window size comes from `skin.hints` (`mainwinwidth`, `mainwinheight`) — `main.cc:75-76,309,1124-1131`; defaults above. A **550×116** wide skin is therefore technically possible in Audacious.
- But **all widgets are positioned from hints** (`main.cc:265-309`; 60+ keys in `skin-ini.cc:34-130`), and each button/slider is a **fixed-size crop** from a sprite sheet (e.g. play `23×18` at `main.cc:964-967`; title buttons `9×9` at `:936-950`). So a wide layout must be hand-placed in `skin.hints`; it is **not portable to real Winamp**.
- Shaded mode, EQ window and masks are **hard-coded 275 wide** (`skin-ini.cc:262-267`; `view.cc:238-240`), so a 550-wide skin has a broken/width-mismatched shade state and a 275-wide EQ.
- Windows are **fixed size** (`setFixedSize`, `window.cc:111,134`); only the playlist is user-resizable (`playlistwin.cc:155-205,258-272`, default 275×232 in `skins_cfg.cc:71-72`).
- Scaling: **only** integer 2× via `double_size` (`plugin.cc:135`; menu at `main.cc:869,896`; `view.cc:242-255`). Implemented with `QPainter::setTransform(scale(2,2))` and **no `SmoothPixmapTransform`** → nearest-neighbour, blocky (`widget.cc:38-45`). No fractional scale, no vector, no per-axis scale.
- HiDPI: no `devicePixelRatio`/`@2x` asset selection in `skins-qt` (no matches). On HiDPI, Qt scales logical pixels; skin art is 1×.
- Text: bitmap font is default (`skins_cfg.cc:39-41`), and is **Latin-only by design** (`main.cc:313-315`: "the skinned bitmap font ... supports only the English alphabet"). System-font rendering exists when `mainwin_use_bitmapfont=false` (`textbox.cc:210-215`), but boxes stay pixel-sized.

### 4.3 Can a `.wsz` be generated from SVG/design assets?

Yes, mechanically:
1. Design each sprite sheet at exact pixel coordinates (see table in §10 spec refs; e.g. `CBUTTONS.BMP` 136×36, `MAIN.BMP` 275×116, `TITLEBAR.BMP` 275×87, `NUMBERS.BMP` 99×13, `PLAYPAUS.BMP` 48×9, `POSBAR.BMP` 307×10, `VOLUME.BMP` 68×433, `SHUFREP.BMP` 92×85, `TEXT.BMP` 155×18, `EQMAIN.BMP` 275×315, `PLEDIT.BMP` 275×≥150).
2. Render SVG → PNG/BMP at 1× with **no antialiasing on the pixel font** (Inkscape CLI `--export-type=png`, `rsvg-convert`, or Pillow for slicing/compositing).
3. Add `skin.hints` (Audacious extension) with `mainwinwidth=550`, `mainwinheight=116` and every element X/Y; optionally `region.txt` for rounded/irregular glass silhouette.
4. Zip with `main.bmp/png` etc. at archive root, rename `.wsz`.
5. Validate in Audacious and optionally in **Webamp** (browser Winamp-2 reimplementation) for a second opinion.

Tooling options: Python 3 + Pillow + `zipfile` (fully scriptable, best for repeatable builds); Inkscape for vector masters; **Skin Forge** (2026, Tauri/Webamp-based editor, macOS) as a GUI; Webamp as preview. Note: **PNG is an Audacious extension** — real Winamp expects BMP; ship BMP for portability.

**Verdict on `.wsz`:** great for a nostalgic, 2×-wide, zero-code proof; poor for "glass + lore + high display quality" because alpha is dropped, scaling is 2× nearest, and text stays pixel-native. It cannot be "adaptive to system fonts/styles" in any meaningful way.

---

## 5. Q4 — Options A–E with cost/risk/fit

Scoring: ✅ strong, ◐ partial, ✗ weak. Effort S ≤ 1 day, M ≤ 1 week, L ≤ 4 weeks part-time, XL > 1 month.

| | Option | Effort | Disk | Runtime | Adapts to system theme/font | 2× wide | Glass/lore | Maintenance | Verdict |
|---|---|---|---|---|---|---|---|---|---|
| **A** | Author Winamp-2 `.wsz`, run in `skins-qt` | **S–M** (art 3–7 d) | +100–300 KB skin (plugin already 322 KB) | negligible; unpacks to temp at load | ✗ (optional system font but pixel layout; Latin bitmap font default) | ✅ via `skin.hints` 550×116; or `double_size` 2× both axes | ◐ pixel glass only; **no alpha/translucency** | none (data file) | **fallback / day-1 visual** |
| **B** | QSS/palette (`qt6ct` QSS or Kvantum) | **S** (hours) | <50 KB | negligible | ✅ full palette/font/icon | ✗ layout unchanged | ◐ gradients/shadows; real blur compositor-dependent | low, but global to all Qt apps / brittle selectors | prototyping layer |
| **B′** | Add QSS loader to `libaudqt` (small fork) | **S** (~20–40 LOC) | ~1 KB | negligible | ✅ | ✗ | ◐ | medium (patch rebase) | cheap upstreamable patch |
| **C** | Fork `qtui` in `audacious-plugins` | **M–L** | same | same | ✅ | ✅ full | ✅ | **high** (merge upstream, replace distro file) | viable, dominated by E |
| **D** | Separate frontend over MPRIS2 + DBus, `audacious -H` | **L–XL** | +2–10 MB app; **second process** | higher (two processes, IPC, polling) | ✅ | ✅ | ✅ (freedom of toolkit) | high (own app + protocol glue) | only if a standalone app is acceptable |
| **E** | **Out-of-tree Qt `IfacePlugin`** (new shell, in-process) | **L** | +300–800 KB `.so` | in-process, native | ✅ | ✅ | ✅ (within QtWidgets) | medium: rebuild when ABI/release changes; root install or custom prefix | **recommended** |

Why E beats C: same UI power, but **no fork to rebase**; it is a separate `General/*.so` and can be removed instantly. Cost: must be reinstalled after Audacious updates and **not officially supported** (README: third-party plugins "at your own risk").

Why E beats D: one process, direct `libaudcore` objects/hooks (no playlist polling, no IPC fidelity loss), no duplicated prefs/dialogs. D would reimplement the player UI for no visual gain that E cannot also achieve.

Why A remains valuable: it validates the "wide + glass" direction with real pixels in <1 week and is the only path that requires **zero compilation**.

---

## 6. Q5 — MPRIS2 / DBus (decides Option D feasibility)

**Both exist and are complete enough for a frontend, with caveats.**

### MPRIS2 (`audacious-plugins/src/mpris2/`)
- Bus name: `org.mpris.MediaPlayer2.audacious` — `plugin.cc:411`
- Object: `/org/mpris/MediaPlayer2` — `plugin.cc:475-477`
- Interfaces: `org.mpris.MediaPlayer2` (`mpris2.xml`) and `org.mpris.MediaPlayer2.Player` (`mpris2-player.xml:2-29`)
- Player properties: `CanControl/CanGoNext/CanGoPrevious/CanPause/CanPlay/CanSeek`, `Metadata` (incl. `mpris:artUrl` at `plugin.cc:236`), `PlaybackStatus`, `Position` (not change-signalled), **writable `Volume`**
- Methods: `Next`, `OpenUri`, `Pause`, `Play`, `PlayPause`, `Previous`, `Seek`, `SetPosition`, `Stop`; signal `Seeked`
- Position/volume refresh timer 4 Hz — `plugin.cc:460`
- **Missing:** `LoopStatus`, `Shuffle`, `Rate`, `MinimumRate`, `MaximumRate`, track list. Repeat/shuffle must come from the core DBus interface.

### Core DBus (`audacious/src/dbus/aud-dbus.xml`)
- Interface `org.atheme.audacious` at `/org/atheme/audacious` (`:24`; name logic `dbus-server.cc:1183-1184`)
- **No signals at all** (`grep -c signal` = 0) → state/playlist changes must be polled or taken from MPRIS `PropertiesChanged`.
- Notable methods: `Play/Pause/PlayPause/Stop` (`:108-117`), `Status` (`:138`), `Time/Seek` (`:166,172`), `Volume/SetVolume` (`:181,189`), `Position/Length` (`:244,262`), `SongTitle/SongFilename/SongLength/SongTuple` (`:268,277,286,304`), `Jump/Add/PlaylistAdd/Delete` (`:316,323,330,364`), `Repeat/ToggleRepeat/Shuffle/ToggleShuffle` (`:387,392,395,400`), `GetActivePlaylist/SetActivePlaylist/NewPlaylist/...` (`:451-476`).
- Headless mode: `audacious -H` — `audacious/src/audacious/main.cc:56,90,184`.

**Verdict:** Option D is feasible (state via MPRIS, playlist via DBus polling), but it buys nothing over E except toolkit freedom, and costs a second process plus a duplicated model/view. Keep as plan C only if the user insists on a non-QtWidgets design (e.g. QML/other language).

---

## 7. Q6 — AIMP "Black Glass v3.1" reference

**Catalog facts (aimp.ru rec_id=294, accessed via search 2026-12-04):** by San4o, published **2012-04-10**, **233 KB**, *Form: Horizontal*, *Tone: Dark*, *Surface: Glossy, Glass*, tags *FHD*, "Special for AIMP3", requires AIMP v3.00+.
An AIMP forum thread "Black Glass 3" (2010-08-08) shows the family's popularity (1M+ downloads for v3) and user requests for "all-in-one" variants.

**Visual language (as declared):** dark, horizontal, glossy glass, full-HD-era chrome — i.e. the "black glass" family: deep graphite/black surfaces, specular highlights and bevels, thin light seams, high-contrast small typography, dense transport cluster on the left, wide info/visualizer field. **Screenshot-level specifics are `UNVERIFIED`**: web fetch to aimp.ru was blocked in this environment and no image was retrieved. Confirm from the catalog preview before locking the moodboard.

**`.acs3` is not usable as an asset:**
- Local file: header bytes `41 43 53 33 02 04 ...` = ASCII `ACS3`; Shannon entropy **7.993 bits/byte**, 256 distinct byte values; `zipfile.is_zipfile()` = **False**.
- AIMP staff state `.acs3` contains "only information for rendering / runtime (machine optimized data)" and **cannot be edited or opened** in SkinEditor without the `.acs3proj` project (AIMP forum topics 52006, 23897). It is a compiled/opaque package, not a ZIP of images.
- Therefore: **visual reference only**. No conversion path to `.wsz`; treat it as a moodboard, not a source of slices.

**Transferable design principles** (from the user's web references, not from AIMP code): restrained glassmorphism (blur only as painted gradient, not live compositor blur), one accent hue over near-black, engraved/condensed display type paired with a neutral UI font, 120–160 ms micro-interactions, a consistent 1.5 px-stroke icon family, and one "lore" motif repeated at 3 scales (monogram, divider, empty-state). Do **not** embed web tech in the player.

---

## 8. Q7 — Stack recommendation + phased plan

### 8.1 Primary: Option E — "Lore Interface" out-of-tree Qt interface plugin

**Toolchain**
- C++17, **Qt 6 Widgets** (host Qt: Debian 6.11.x; upstream minimum 6.0; avoid QML/Qt Quick — `qt6-declarative` is not a guaranteed dep).
- **Meson** (matches upstream; CMake also fine) producing `shared_module('loreui', name_prefix: '', install_dir: plugindir + '/General')`.
- Link `libaudcore` + `libaudqt`; headers from `audacious-dev` (`/usr/include/libaudcore`, `/usr/include/libaudqt`, `audacious.pc`). Note: `audacious.pc` exposes only `-laudcore`; add `-laudqt` manually.
- Start from `audacious-plugins/src/qtui/qtui.cc` + `main_window.cc` as a skeleton; keep `audqt::QtIfacePlugin` for prefs/file/jump/about dialogs.
- Styling: QSS for standard widgets + custom `paintEvent` for the glass chrome (cached gradient pixmaps). Icons: `QIcon::fromTheme` with bundled SVG/PNG fallbacks. No live blur; no `QGraphicsBlurEffect` on the whole window.
- Install: copy `.so` to `<plugindir>/General/` (Debian `/usr/lib/x86_64-linux-gnu/audacious/General/`, Arch `/usr/lib/audacious/General/`, Fedora `/usr/lib64/audacious/General/`) or build Audacious with `-Dprefix=$HOME/.local`.
- ABI: plugin version 49; recompile on every Audacious release that bumps `_AUD_PLUGIN_VERSION`.

**Plugin shape (signatures only — Ivan writes the body)**
```cpp
class LoreUI : public audqt::QtIfacePlugin {
public:
  static constexpr PluginInfo info =
      {N_("Lore Interface"), PACKAGE, nullptr, &lore_prefs, PluginQtOnly};
  constexpr LoreUI() : QtIfacePlugin(info) {}
  bool init() override;      // audqt::init(); construct MainWindow; restore geometry
  void cleanup() override;   // delete window; audqt::cleanup()
  void run() override;       // QApplication::exec()
  void quit() override;      // quit after window destroyed
  void show(bool) override;  // show/raise or hide
};
EXPORT LoreUI aud_plugin_instance;   // pattern: src/qtui/qtui.cc:35-100
```
Data access: `Playlist::by_index()` (`audacious/src/libaudcore/playlist.h:128`), `n_entries()` (`:190`), `entry_tuple()` (`:230`), playback via `aud_drct_*`, hooks `"playlist update"`, `"playback begin/stop/seek"`, `"title change"`.

**Phases**
| Phase | Duration | Scope | Acceptance criteria | Verify |
|---|---|---|---|---|
| **POC** | 3–5 d | Loadable plugin; 1100×340 window; title/artist, time, seek, play/pause/prev/next, volume; system palette/font; works on X11 & Wayland | Appears as "Lore Interface" in Settings → Appearance; switching to it does not restart; `playerctl status` matches UI; no crash on close; RSS delta < 40 MB | `ninja -C build`, `sudo install -m644 build/loreui.so …/General/`, `audacious`, `playerctl -p audacious status` |
| **MVP** | 2–3 wk part-time | Playlist pane (tabs, search, drag-drop, context menu), album art, repeat/shuffle/queue, EQ/prefs via audqt, saved geometry, QSS theme + light/dark from palette | All daily actions without opening stock Qt UI; 550–1400 px widths usable; keyboard shortcuts; no layout break at 125/150/200 % scale | manual checklist; `QT_SCALE_FACTOR=1.5`, `QT_QPA_PLATFORM=wayland`; screenshot diff |
| **Polish** | continuous | Lore art direction (monogram/divider/empty state), 120–160 ms hover/press, bundled icon set, display font with Cyrillic, contrast ≥ 4.5:1, reduced-motion respect, packaging (AUR/PKGBUILD or local .deb), README/licence | Passes a11y contrast script; idle CPU ≈ 0 %; release tarball reproducible; license file present | `contrast` script, `perf stat`, clean-room install |

**Effort: L.** Main risk is scope, not technical feasibility.

### 8.2 Fallback: Option A — wide `.wsz`

- Canvas `main.png` 550×116 (or 550×232 if 2× height is acceptable), `skin.hints` with `mainwinwidth=550`, `mainwinheight=116`, all element X/Y; `region.txt` for silhouette; `pledit.png` 550+ wide (playlist is resizable).
- `double_size` off if the art is already wide; on only if you want the whole skin 2×.
- Build pipeline: SVG masters → PNG at 1× → Python/Pillow slice+composite → `zipfile` → `.wsz`; drop onto the Audacious window (4.6.2 supports it, `main.cc:591`).
- Acceptance: no `Skin does not contain a "…" pixmap` errors in stderr; every hint-placed control lands on its art; 550-wide window with no clipping; playlist resize works; shade mode either hidden or re-authored at 275.
- **Effort: S–M.** Use it as the art-direction prototype even if E is the destination.

### 8.3 Recommended sequencing
1. **Week 1:** Option A wide mock (validates composition/art, zero code) **and** a qt6ct QSS palette experiment on stock `qtui` (validates colors/typography).
2. **Weeks 2–4:** Option E POC → MVP using the validated art.
3. **Then:** polish + packaging; keep the `.wsz` as a shareable artifact.

---

## 9. Q8 — Questions the user must answer

### Blocking (answers change the plan)
1. **Distro + desktop + session:** which distro, and X11 or Wayland? (Winamp interface needs Xwayland; a custom Qt plugin works on both.)
2. **Audacious version:** distro package or latest 4.6.2? Qt5 or Qt6? (Assume Qt6 unless stated.)
3. **Build tolerance:** willing to compile a plugin and install to `/usr/lib…/audacious/General` with root, or build Audacious under `~/.local`? If "no compilation", we must choose A/B.
4. **Ambition:** look-only (colors/typography) vs layout change (new composition, 2× wide) vs full shell? This is the A/B vs E fork.
5. **Target geometry:** exact window size/aspect and minimum (e.g. 1100×340; 1280×400; separate playlist window or docked?).
6. **Control set:** transport, seek, volume, playlist tabs/search, queue, EQ, album art, spectrum/visualizer, lyrics, tray/media keys — which are must-have?
7. **Adaptivity contract:** must follow system light/dark + font + icon theme, or is a fixed obsidian theme acceptable with system font only?
8. **Typography/language:** Russian UI? Cyrillic display font needed? (Bitmap skin font is Latin-only; a custom shell has no such limit.)

### Nice-to-know
9. True desktop blur acceptable only on KDE/X11? Or painted-glass illusion?
10. Animation budget: ambient sheen/parallax vs zero motion; reduced-motion support?
11. Packaging: personal only, or shareable (`.wsz` file / AUR / .deb / GitHub release)?
12. Licensing of artwork and fonts (OFL/GPL-compatible?).
13. Maintenance appetite: rebuild after each Audacious update (E), or never touch it again (A)?
14. Multiple instances, portable mode, Flatpak/Snap constraints (Flatpak sandbox affects plugin dirs and DBus).
15. Accessibility: contrast target, screen-reader labels, keyboard-only path.

### Готовые вопросы (RU, blocking)
1. Дистрибутив, DE и сессия — X11 или Wayland?
2. Версия Audacious (4.6.2 или из репозитория)? Qt5 или Qt6?
3. Готовы собирать плагин и ставить его в системную папку (root) или собрать Audacious в `~/.local`? Если нет — остаётся только скин.
4. Что важнее: только внешний вид или новая компоновка (широкое окно, другая структура)?
5. Целевой размер/пропорции окна и минимальный размер? Плейлист — в том же окне или отдельным?
6. Обязательные элементы: транспорт, перемотка, громкость, плейлист/поиск, очередь, эквалайзер, обложка, спектр, лирика, трей?
7. Должно ли следовать системной теме/шрифту/иконкам, или фиксированная тёмная тема + системный шрифт?
8. Нужен ли русский интерфейс и кириллический акцидентный шрифт?

---

## 10. Evidence index (re-checkable)

### Repo facts (tag 4.6.2)
| Claim | File:line |
|---|---|
| Interface plugin is single-instance | `audacious/src/libaudcore/plugin-init.cc:92` |
| `use_qt` default TRUE | `audacious/src/libaudcore/config.cc:45` |
| Qt6 default / Qt5 opt-in | `audacious-plugins/meson_options.txt:6,8`; `meson.build:61-72` |
| `skins`/`qtui` defaults | `audacious-plugins/meson_options.txt:13,15,17` |
| Build routing for UIs/skins | `audacious-plugins/src/meson.build:115,163,171,219,247` |
| Qt UI identity | `audacious-plugins/src/qtui/qtui.cc:35-41` |
| Winamp Qt identity / flags | `audacious-plugins/src/skins-qt/plugin.cc:60-68` |
| Winamp GTK identity | `audacious-plugins/src/skins/plugin.cc:51-56` |
| README "Winamp 2 skins" | `audacious-plugins/README.md:15-18` |
| `.wsz/.zip` only | `audacious-plugins/src/skins-qt/skins_util.cc:126-134`; `main.cc:591-592` |
| bmp/png/xpm loader | `skins_util.cc:86-98` |
| alpha dropped (RGB32) | `skins-qt/skin.cc:106-109` |
| hint-based element placement | `skins-qt/main.cc:265-309`; `skin-ini.cc:34-130` |
| default 275×116 | `skins-qt/skin.h:157-158`; `main.h:27-28` |
| double_size = 2× nearest | `skins-qt/plugin.cc:135`; `widget.cc:38-45`; `view.cc:242-255` |
| bitmap font Latin-only | `skins-qt/main.cc:313-315`; `skins_cfg.cc:39-41` |
| shade/EQ fixed 275 | `skins-qt/skin-ini.cc:262-267`; `view.cc:238-240` |
| Wayland → Xwayland | `skins-qt/view.cc:61-90`; `plugin.cc:177-183` |
| dark CSS compiled in | `audacious/src/libaudqt/dark-theme.cc:35,180-186` |
| only Native/Dark theme | `audacious/src/libaudqt/prefs-window-qt.cc:237-238,273-277` |
| icon theme key | `audacious/src/libaudqt/audqt.cc:56,80-108,168` |
| qtui default size 768×480 | `audacious-plugins/src/qtui/settings.cc:32-33` |
| geometry persistence | `audacious-plugins/src/qtui/main_window.cc:293-305` |
| `QtIfacePlugin` API | `audacious/src/libaudqt/iface.h:31-60` |
| `IfacePlugin` pure virtuals | `audacious/src/libaudcore/plugin.h:519-535` |
| plugin ABI 49 | `audacious/src/libaudcore/plugin.h:50-51` |
| fixed plugin dirs only | `audacious/src/libaudcore/plugin-load.cc:35-37,161-163` |
| MPRIS bus/object | `audacious-plugins/src/mpris2/plugin.cc:411,475-477` |
| MPRIS capabilities | `audacious-plugins/src/mpris2/mpris2-player.xml:2-29` |
| artUrl | `audacious-plugins/src/mpris2/plugin.cc:236` |
| core DBus interface | `audacious/src/dbus/aud-dbus.xml:24` (no signals) |
| headless flag | `audacious/src/audacious/main.cc:56,90,184` |
| Playlist API | `audacious/src/libaudcore/playlist.h:128,190,219,230` |

### Packaging (verified locally / by search)
- Debian 4.6.1-2: downloaded debs, `dpkg-deb -c/-I`; files/sizes as in §1.3.
- Arch 4.6.2-2: https://archlinux.org/packages/extra/x86_64/audacious-plugins/ (page dated 2026-11-16; file list includes `skins-qt.so`, `skins.so`, `qtui.so`, `gtkui.so`; installed 7.8 MB).
- Fedora rawhide 4.6.1-1.fc45: https://packages.fedoraproject.org/pkgs/audacious-plugins/audacious-plugins/fedora-rawhide.html (file list includes all four interfaces; Qt6 + GTK3 deps).
- Official download/version statement: https://audacious-media-player.org/download (current stable 4.6.2, 2026-10-19; "Qt 6 ... by default, GTK 3 ... fallback").
- Release notes: GitHub Releases API, `audacious-plugins-4.6.2` published 2026-10-19T19:53:39Z.

### External references (web search, accessed 2026-12-04)
- `.wsz` structure/spec: http://justsolve.archiveteam.org/wiki/Winamp_Skin ; https://wiki.winamp.com/wiki/Main ; WACUP mirror of Strider's *Unofficial WinAMP Skin Specifications* (PDF) and *Winamp Skinning Tutorial 1.5.0* (PDF).
- Webamp sprite map / browser preview: https://webamp.org (project `jordaneldredge/webamp`; `skinSprites.ts` is the canonical coordinate table).
- Skin Forge (2026 GUI editor): https://github.com/dragontpe/skin-forge.
- qt6ct QSS injection: https://github.com/trialuser02/qt6ct (README lists `~/.config/qt6ct/qss`, `~/.local/share/qt6ct/qss`, `/usr/share/qt6ct/qss`); Arch BBS thread 301583 confirms the Style Sheets tab applies QSS to Qt apps.
- Qt theming env vars (`QT_QPA_PLATFORMTHEME`, `QT_STYLE_OVERRIDE`): Qt docs / `wayland-ricing-guide` ch. 36.
- AIMP Black Glass v3.1: https://aimp.ru/?do=catalog&rec_id=294 (metadata: 2012-04-10, 233 KB, Horizontal/Dark/Glossy+Glass/FHD/AIMP3); forum thread https://aimp.ru/forum/index.php?topic=21885.0.
- `.acs3` opaque/compiled: https://fileinfo.com/extension/acs3 ; AIMP forum topics 52006 and 23897 (staff: "contains only information for rendering/runtime (machine optimized data)"; requires `.acs3proj` to edit).

---

## 11. Risks / open uncertainties

| Risk | Impact | Mitigation |
|---|---|---|
| **No user plugin dir** (`plugin-load.cc:161-163`) | install requires root or custom prefix | POC in `~/.local` prefix; document `sudo install`; or package |
| **ABI bump per release** (49 at 4.6.x) | plugin stops loading after update | pin to release, rebuild in CI/manual; version check in README |
| **Third-party plugin unsupported** | upstream may change `libaudqt` API | keep plugin thin; prefer stable `libaudcore` APIs; track master |
| **Wayland** | custom Qt UI is fine, but global hotkeys/X11 features differ; Winamp interface needs Xwayland | test both; avoid X11-only code |
| **QSS via qt6ct is global** | themes every Qt app, may fight Audacious Dark | use Native theme; scope via dedicated `XDG_CONFIG_HOME` launcher if needed |
| **Glass realism** | QtWidgets has no portable live blur; full-window blur is expensive | painted gradients/noise/highlights; optional compositor blur only on KDE |
| **HiDPI in skins-qt** | 1× art may look soft at 150–200 % | custom shell renders at device pixel ratio; `.wsz` accept softness |
| **`.wsz` wide layout not portable** | only Audacious honors `skin.hints` | treat as Audacious-specific artifact |
| **`.acs3` unusable** | no direct asset extraction | use catalog preview as moodboard only |
| **AIMP visuals unverified** | moodboard may drift | user confirms preview/screenshots before art lock |
| **Runtime QSS injection untested here** | POC may fail on some setups | test qt6ct + Kvantum on the user's distro in week 1 |

**Confidence**
- Repo/API/format facts: **high** (tagged source, line-checked).
- Packaging facts: **high** for Debian (local .deb), **high** for Arch/Fedora (official file lists).
- `.wsz` wide-layout feasibility: **high** for loading/geometry; **medium** for visual quality at 550 px.
- qt6ct/QSS injection into Audacious: **medium** (mechanism verified, not executed).
- AIMP visual specifics: **low** (`UNVERIFIED`, no screenshot retrieved).
- Effort estimates: **medium** (comparable OSS UI plugins, no formal benchmark).
