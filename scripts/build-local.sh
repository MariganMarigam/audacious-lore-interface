#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

DEV="${DEV_PREFIX:-.research-cache/debs/x}"
INCLUDES=()
if [[ -d "$DEV/usr/include" ]]; then
  INCLUDES=(-I"$DEV/usr/include" -I"$DEV/usr/include/x86_64-linux-gnu")
fi

SOURCES=(
  src/loreui.cc
  src/main_window.cc
  src/player_bridge.cc
  src/playlist_model.cc
  src/watch_log.cc
  src/theme.cc
  src/station_widgets.cc
)

mkdir -p build
g++ -std=c++17 -Os -fvisibility=hidden -fvisibility-inlines-hidden -Wall -Wextra -fPIC -shared -s \
  -D'EXPORT=__attribute__((visibility("default")))' -DHAVE_GETTEXT \
  "${INCLUDES[@]}" \
  $(pkg-config --cflags Qt6Widgets) \
  "${SOURCES[@]}" -o build/loreui.so \
  $(pkg-config --libs Qt6Widgets) \
  -L/usr/lib/x86_64-linux-gnu -l:libaudcore.so.5 -l:libaudqt.so.3
echo "built build/loreui.so"
