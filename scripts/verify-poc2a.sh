#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

./scripts/build-local.sh

test -f build/loreui.so
size=$(stat -c%s build/loreui.so)
test "$size" -lt 204800

nm -D --defined-only build/loreui.so > build/exports.txt
grep -q ' aud_plugin_instance$' build/exports.txt

if grep -R "Q_OBJECT" src; then
    echo "FAIL: Q_OBJECT requires moc" >&2
    exit 1
fi

nm -D --undefined-only build/loreui.so | c++filt > build/imports.txt

required_imports=(
    "Playlist::active_playlist"
    "Playlist::n_playlists"
    "Playlist::by_index"
    "Playlist::get_title"
    "Playlist::n_entries"
    "Playlist::entry_tuple"
    "Playlist::get_position"
    "Playlist::set_position"
    "Playlist::total_length_ms"
    "Playlist::activate"
    "Playlist::start_playback"
    "hook_associate"
    "aud_drct_play"
)

for symbol in "${required_imports[@]}"; do
    if ! grep -q "$symbol" build/imports.txt; then
        echo "FAIL: missing import $symbol" >&2
        exit 1
    fi
done

grep -q 'QTableView' build/imports.txt
grep -q 'QTabBar' build/imports.txt
grep -q 'QDockWidget' build/imports.txt

readelf -d build/loreui.so > build/dynamic.txt
grep -q 'libaudcore.so.5' build/dynamic.txt
grep -q 'libaudqt.so.3' build/dynamic.txt
grep -q 'libQt6Widgets.so.6' build/dynamic.txt

ldd build/loreui.so > build/ldd.txt
if grep -q 'not found' build/ldd.txt; then
    echo "FAIL: unresolved shared library" >&2
    grep 'not found' build/ldd.txt >&2
    exit 1
fi

# QStringLiteral stores UTF-16, so search the UTF-16LE strings.
strings -el build/loreui.so > build/strings16.txt
grep -q '#C77B45' build/strings16.txt
grep -q '#35E0C8' build/strings16.txt

grep -q 'setInterval(50)' src/watch_log.cc

printf 'loreui.so size: %s bytes\n' "$size"
echo "PASS: POC-2a static checks"
