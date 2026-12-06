#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

./scripts/build-local.sh

test -f build/loreui.so
size=$(stat -c%s build/loreui.so)
test "$size" -lt 307200

nm -D --defined-only build/loreui.so > build/exports.txt
grep -q ' aud_plugin_instance$' build/exports.txt

if grep -R "Q_OBJECT" src; then
    echo "FAIL: Q_OBJECT requires moc" >&2
    exit 1
fi

nm -D --undefined-only build/loreui.so | c++filt > build/imports.txt

required_imports=(
    "audqt::art_request_current"
    "audqt::art_request"
    "aud_visualizer_add"
    "aud_visualizer_remove"
    "aud_set_bool"
    "aud_get_bool"
    "Playlist::new_playlist"
    "Playlist::remove_playlist"
    "Playlist::set_title"
    "Playlist::remove_selected"
)

for symbol in "${required_imports[@]}"; do
    if ! grep -q "$symbol" build/imports.txt; then
        echo "FAIL: missing import $symbol" >&2
        exit 1
    fi
done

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

grep -q 'art_request_current' src/main_window.cc
grep -q 'PositionAtCenter' src/watch_log.cc
grep -q 'render_mono_pcm' src/station_widgets.cc
if grep -q 'rotate(-35' src/station_widgets.cc; then
    echo "FAIL: stale sonar sweep literal" >&2
    exit 1
fi

# QStringLiteral stores UTF-16LE; check user-visible console strings.
strings -el build/loreui.so > build/strings16.txt
grep -q 'Show or hide the playlist' build/strings16.txt
grep -q 'PLAYING' build/strings16.txt
grep -q 'RENAME' build/strings16.txt
grep -q 'Save playlist' build/strings16.txt

printf 'loreui.so size: %s bytes\n' "$size"
echo "PASS: POC-4 static checks"
