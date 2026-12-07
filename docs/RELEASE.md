# Release and update process

## Versioning

- Plugin: semantic version, for example `0.1.0`.
- Package: `audacious-lore-interface_<version>_amd64.deb`.
- Tag: `v<version>`.
- Compatibility is stated in `compat.json` and in the release notes:
  plugin version, Audacious version, plugin ABI, Qt version, OS, architecture, sha256.

## Release checklist

1. Update `CHANGELOG.md`.
2. Build and package:

   ```bash
   VERSION=0.1.0 ./scripts/build-deb.sh
   ```

3. Verify the package:

   ```bash
   dpkg-deb -I build/audacious-lore-interface_0.1.0_amd64.deb
   dpkg-deb -c build/audacious-lore-interface_0.1.0_amd64.deb
   sha256sum -c build/sha256sums.txt
   ```

4. Install locally and verify:

   ```bash
   sudo apt install ./build/audacious-lore-interface_0.1.0_amd64.deb
   audacious
   ```

   Check Settings, Appearance, Interface, Lore Interface; transport; Watch Log; Equalizer; visualization.

5. Commit and tag:

   ```bash
   git add -A
   git commit -m "release: v0.1.0"
   git tag -a v0.1.0 -m "v0.1.0"
   git push origin main
   git push origin v0.1.0
   ```

6. Create the GitHub release:

   ```bash
   gh release create v0.1.0 \
     --title "v0.1.0 - Deep-Sea Station" \
     --notes-file docs/RELEASE_NOTES_v0.1.0.md \
     build/audacious-lore-interface_0.1.0_amd64.deb \
     build/loreui.so \
     build/compat.json \
     build/sha256sums.txt
   ```

## When Audacious updates

The plugin declares `_AUD_PLUGIN_VERSION` (48 for Audacious 4.5.1). Audacious checks it when loading:

- ABI unchanged: the existing plugin keeps working.
- ABI changed: the plugin is skipped. Audacious probes other interface plugins and falls back to the stock Qt UI. No crash, no broken startup.

A new plugin build is required for the new ABI. Release it as `v0.1.1` or `v0.2.0` with `compat.json` naming the new Audacious version and ABI.

## How update.sh behaves

`scripts/update.sh` does **not** rebuild the plugin. It reads the installed Audacious version, scans recent GitHub releases, and installs the newest `.deb` whose `compat.json` targets the same Audacious series (for example `4.5`).

- Match found: installs that `.deb`.
- No match: exits with instructions to run `scripts/rebuild.sh`.
- A mismatched binary would not load; the script refuses that path.

## Local rebuild

`scripts/rebuild.sh` is the path to use immediately after a new Audacious release, before an official plugin build exists.

It requires `audacious-dev`, `build-essential`, `pkg-config`, `qt6-base-dev`, builds `build/loreui.so` against the installed headers, and installs it into the Audacious plugin directory.

If the new Audacious changed an API used by the plugin, the build fails and the source needs a small update. That is expected for a binary plugin.

## Update levels

1. **Manual, shipped now.** `scripts/update.sh` installs the newest release for the installed Audacious series.
2. **Local rebuild.** `scripts/rebuild.sh` compiles against the installed Audacious when no release exists.
3. **Fully automatic, optional later.** Publish a signed apt repository on GitHub Pages:

   ```
   deb [signed-by=/usr/share/keyrings/lore-interface.gpg] https://<user>.github.io/audacious-lore-interface/ stable main
   ```

   Then `apt upgrade` and `unattended-upgrades` update the plugin automatically. Publish separate package names per Audacious series, for example `audacious-lore-interface-4.5` and `audacious-lore-interface-4.6`, each with a bounded `Depends` on its Audacious series. This is the only true automatic path and is out of scope for v0.1.0.

## What never to do

- Do not patch or replace Audacious binaries.
- Do not bundle Qt or Audacious libraries.
- Do not add an upper bound on Audacious to the plugin package; it would block system updates.
- Do not auto-rebuild a binary plugin silently; rebuild explicitly and publish a new release.
