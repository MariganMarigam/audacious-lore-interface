#!/usr/bin/env bash
# Update audacious-lore-interface to the newest release built for the installed Audacious.
set -euo pipefail

REPO="MariganMarigam/audacious-lore-interface"
API="https://api.github.com/repos/${REPO}/releases?per_page=20"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

command -v curl >/dev/null || { echo "curl is required" >&2; exit 1; }
command -v python3 >/dev/null || { echo "python3 is required" >&2; exit 1; }

INSTALLED_AUD="$(dpkg-query -W -f='${Version}' audacious 2>/dev/null | cut -d- -f1 || true)"
[[ -n "$INSTALLED_AUD" ]] || { echo "Audacious is not installed." >&2; exit 1; }
INSTALLED_SERIES="${INSTALLED_AUD%.*}"

curl -fsSL "$API" -o "$TMP/releases.json"

MATCH="$(
python3 - "$TMP/releases.json" "$INSTALLED_AUD" "$INSTALLED_SERIES" "$TMP" <<'PY'
import json, subprocess, sys
releases = json.load(open(sys.argv[1]))
installed = sys.argv[2]
series = sys.argv[3]
tmp = sys.argv[4]
for rel in releases:
    assets = rel.get("assets", [])
    compat = next((a for a in assets if a["name"] == "compat.json"), None)
    deb = next((a for a in assets if a["name"].endswith("_amd64.deb")), None)
    if not compat or not deb:
        continue
    path = f"{tmp}/compat-{rel['tag_name']}.json"
    subprocess.run(["curl", "-fsSL", compat["browser_download_url"], "-o", path], check=True)
    data = json.load(open(path))
    target = data.get("audacious", "")
    if target == installed or target.startswith(series + "."):
        print(rel["tag_name"], deb["browser_download_url"])
        break
PY
)"

if [[ -z "$MATCH" ]]; then
    echo "No published release matches Audacious ${INSTALLED_AUD} yet." >&2
    echo "Audacious will use the stock Qt UI until a matching build exists." >&2
    echo
    echo "Build locally against your installed audacious-dev:" >&2
    echo "  git clone https://github.com/${REPO}.git" >&2
    echo "  cd audacious-lore-interface" >&2
    echo "  ./scripts/rebuild.sh" >&2
    exit 1
fi

read -r TAG DEB_URL <<< "$MATCH"
echo "Installing ${TAG} for Audacious ${INSTALLED_AUD} ..."
curl -fsSL "$DEB_URL" -o "$TMP/plugin.deb"
sudo apt install -y "$TMP/plugin.deb"

echo
echo "Updated. Open Audacious -> Settings -> Appearance -> Interface -> Lore Interface."
