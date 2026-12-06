#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

./scripts/build-local.sh

test -f build/loreui.so
size=$(stat -c%s build/loreui.so)
printf 'loreui.so size: %s bytes\n' "$size"
test "$size" -lt 153600

nm -D --defined-only build/loreui.so | grep -q ' aud_plugin_instance$'
readelf -d build/loreui.so | grep -q 'Shared library: \[libaudcore.so.5\]'
readelf -d build/loreui.so | grep -q 'Shared library: \[libaudqt.so.3\]'
readelf -d build/loreui.so | grep -q 'Shared library: \[libQt6Widgets.so.6\]'

if ldd build/loreui.so | grep -q 'not found'; then
    echo "FAIL: unresolved shared library" >&2
    ldd build/loreui.so | grep 'not found' >&2
    exit 1
fi

echo "PASS: static checks"
