#!/usr/bin/env bash
# Install the latest audacious-lore-interface release, or a local .deb.
set -euo pipefail

REPO="MariganMarigam/audacious-lore-interface"
API="https://api.github.com/repos/${REPO}/releases/latest"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

if [[ $# -ge 1 && -f "$1" ]]; then
    DEB="$1"
else
    curl -fsSL "$API" -o "$TMP/release.json"
    DEB_URL="$(python3 - "$TMP/release.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
for a in d.get("assets", []):
    if a["name"].endswith("_amd64.deb"):
        print(a["browser_download_url"])
        break
PY
)"
    [[ -n "$DEB_URL" ]] || { echo "No .deb asset found in the latest release" >&2; exit 1; }
    DEB="$TMP/plugin.deb"
    curl -fsSL "$DEB_URL" -o "$DEB"
fi

sudo apt install -y "$DEB"

echo
echo "Installed. Open Audacious -> Settings -> Appearance -> Interface -> Lore Interface."
