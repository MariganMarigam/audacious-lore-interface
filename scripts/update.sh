#!/usr/bin/env bash
# Update audacious-lore-interface from the latest GitHub release.
set -euo pipefail

REPO="MariganMarigam/audacious-lore-interface"
API="https://api.github.com/repos/${REPO}/releases/latest"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

INSTALLED_AUD="$(dpkg-query -W -f='${Version}' audacious 2>/dev/null | cut -d- -f1 || true)"
[[ -n "$INSTALLED_AUD" ]] || { echo "Audacious is not installed" >&2; exit 1; }

curl -fsSL "$API" -o "$TMP/release.json"

COMPAT_URL="$(python3 - "$TMP/release.json" <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
for a in d.get("assets", []):
    if a["name"] == "compat.json":
        print(a["browser_download_url"])
        break
PY
)"

if [[ -n "$COMPAT_URL" ]]; then
    curl -fsSL "$COMPAT_URL" -o "$TMP/compat.json"
    REL_AUD="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1])).get("audacious",""))' "$TMP/compat.json")"
    REL_ABI="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1])).get("abi",""))' "$TMP/compat.json")"
    echo "Installed Audacious: ${INSTALLED_AUD}"
    echo "Release targets:     ${REL_AUD} (ABI ${REL_ABI})"
    if [[ "${INSTALLED_AUD%.*}" != "${REL_AUD%.*}" ]]; then
        echo "Warning: the latest release targets a different Audacious series." >&2
        echo "A mismatched ABI will not load; Audacious falls back to the stock Qt UI." >&2
    fi
fi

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

curl -fsSL "$DEB_URL" -o "$TMP/plugin.deb"
sudo apt install -y "$TMP/plugin.deb"

echo
echo "Updated. Open Audacious -> Settings -> Appearance -> Interface -> Lore Interface."
echo "If the plugin does not appear, the Audacious ABI may have changed; check the release notes."
