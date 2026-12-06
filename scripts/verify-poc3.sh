#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

./scripts/build-local.sh

test -f build/loreui.so
size=$(stat -c%s build/loreui.so)
test "$size" -lt 256000

nm -D --defined-only build/loreui.so > build/exports.txt
grep -q ' aud_plugin_instance$' build/exports.txt

if grep -R "Q_OBJECT" src; then
    echo "FAIL: Q_OBJECT requires moc" >&2
    exit 1
fi

nm -D --undefined-only build/loreui.so | c++filt > build/imports.txt

required_imports=(
    "audqt::register_dock_host"
    "audqt::unregister_dock_host"
    "audqt::menu_action"
    "audqt::menu_get_by_id"
    "audqt::equalizer_show"
    "audqt::equalizer_hide"
    "audqt::prefswin_show"
    "audqt::prefswin_show_plugin_page"
    "audqt::fileopener_show"
    "audqt::urlopener_show"
    "audqt::songwin_show"
    "audqt::aboutwindow_show"
    "audqt::log_inspector_show"
    "audqt::infowin_show_current"
    "aud_visualizer_add"
    "aud_visualizer_remove"
    "aud_drct_play_pause"
    "aud_drct_stop"
    "aud_get_bool"
)

for symbol in "${required_imports[@]}"; do
    if ! grep -q "$symbol" build/imports.txt; then
        echo "FAIL: missing import $symbol" >&2
        exit 1
    fi
done

grep -q 'QMenu' build/imports.txt
grep -q 'QDockWidget' build/imports.txt
grep -q 'QToolButton' build/imports.txt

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

grep -q 'register_dock_host' src/main_window.cc
grep -q 'menu_get_by_id' src/main_window.cc
grep -q 'equalizer_show' src/main_window.cc
grep -q 'aud_visualizer_add' src/station_widgets.cc

# QStringLiteral stores UTF-16LE; check user-visible console strings.
strings -el build/loreui.so > build/strings16.txt
grep -q 'SYSTEM' build/strings16.txt
grep -q 'LEVIATHAN // SYSTEMS' build/strings16.txt
grep -q 'Sonar' build/strings16.txt

printf 'loreui.so size: %s bytes\n' "$size"
echo "PASS: POC-3 static checks"
