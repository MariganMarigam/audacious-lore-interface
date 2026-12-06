#!/usr/bin/env bash
# Build the audacious-lore-interface .deb from the current tree.
set -euo pipefail
cd "$(dirname "$0")/.."

VERSION="${VERSION:-0.1.0}"
VERSION="${VERSION#v}"
ARCH="amd64"
PKG="audacious-lore-interface"
MULTIARCH="$(dpkg-architecture -qDEB_HOST_MULTIARCH)"
STAGE="build/deb"
OUT="build/${PKG}_${VERSION}_${ARCH}.deb"

if [[ "${SKIP_BUILD:-0}" != "1" ]]; then
    ./scripts/build-local.sh
fi

rm -rf "$STAGE"
mkdir -p "$STAGE/DEBIAN"
mkdir -p "$STAGE/usr/lib/${MULTIARCH}/audacious/General"
mkdir -p "$STAGE/usr/share/doc/${PKG}"

install -m 644 build/loreui.so "$STAGE/usr/lib/${MULTIARCH}/audacious/General/loreui.so"
install -m 644 README.md "$STAGE/usr/share/doc/${PKG}/README.md"
install -m 644 LICENSE "$STAGE/usr/share/doc/${PKG}/copyright"
[[ -f CHANGELOG.md ]] && install -m 644 CHANGELOG.md "$STAGE/usr/share/doc/${PKG}/CHANGELOG.md"
[[ -f docs/install-and-updates.md ]] && install -m 644 docs/install-and-updates.md "$STAGE/usr/share/doc/${PKG}/INSTALL.md"

cat > "$STAGE/DEBIAN/control" <<EOF
Package: ${PKG}
Version: ${VERSION}
Section: sound
Priority: optional
Architecture: ${ARCH}
Depends: audacious (>= 4.5.1), libaudcore5t64, libaudqt3, libqt6widgets6, libc6, libstdc++6
Maintainer: MariganMarigam <MariganMarigam@users.noreply.github.com>
Description: Deep-Sea Station interface plugin for Audacious
 A lightweight, lore-driven Qt interface plugin for Audacious.
 Replaces the main window with a station console: transport, playlist,
 equalizer, visualizer and stock Audacious dialogs.
EOF

dpkg-deb --build --root-owner-group "$STAGE" "$OUT"

AUD_VERSION="$(dpkg-query -W -f='${Version}' audacious 2>/dev/null | cut -d- -f1 || echo unknown)"
ABI="$(grep -m1 '#define _AUD_PLUGIN_VERSION ' /usr/include/*/libaudcore/plugin.h 2>/dev/null | awk '{print $3}' || true)"
ABI="${ABI:-48}"
QT_VERSION="$(pkg-config --modversion Qt6Widgets 2>/dev/null || echo unknown)"
OS_VERSION="$(grep '^VERSION_ID=' /etc/os-release | cut -d= -f2 | tr -d '"' || echo unknown)"
SHA="$(sha256sum "$OUT" | awk '{print $1}')"

cat > build/compat.json <<EOF
{
  "plugin": "${VERSION}",
  "audacious": "${AUD_VERSION}",
  "abi": ${ABI},
  "qt": "${QT_VERSION}",
  "os": "Ubuntu ${OS_VERSION}",
  "arch": "${ARCH}",
  "deb": "$(basename "$OUT")",
  "sha256": "${SHA}"
}
EOF

sha256sum "$OUT" build/loreui.so > build/sha256sums.txt

echo "built $OUT"
echo "built build/compat.json"
echo "built build/sha256sums.txt"
