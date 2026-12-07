#!/usr/bin/env bash
# Rebuild the plugin against the installed Audacious and install it.
set -euo pipefail
cd "$(dirname "$0")/.."

if ! compgen -G "/usr/include/*/libaudcore/plugin.h" >/dev/null; then
    echo "audacious-dev is required. Install the build dependencies:" >&2
    echo "  sudo apt install audacious-dev build-essential pkg-config qt6-base-dev" >&2
    exit 1
fi

./scripts/build-local.sh

MULTIARCH="$(gcc -print-multiarch 2>/dev/null || dpkg-architecture -qDEB_HOST_MULTIARCH)"
sudo install -Dm644 build/loreui.so "/usr/lib/${MULTIARCH}/audacious/General/loreui.so"

echo "Rebuilt against the installed Audacious."
echo "Restart Audacious and select Settings -> Appearance -> Interface -> Lore Interface."
