#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

if [[ $# != 2 ]]; then
    printf 'Usage: %s MESON_BUILD_DIRECTORY DESTDIR\n' "$0" >&2
    exit 2
fi

build=$(realpath "$1")
stage=$(realpath -m "$2")
src=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/../.." && pwd)
app_id=io.github.paullinux_gn.Sett
prefix=/usr/lib/sett
app="$stage$prefix"

test "$stage" != /
test "$(meson introspect "$build" --buildoptions | python3 -c 'import json,sys; print(next(o["value"] for o in json.load(sys.stdin) if o["name"] == "prefix"))')" = "$prefix"
DESTDIR="$stage" meson install -C "$build" --no-rebuild

install -Dm755 "$src/build-aux/packaging/sett-launcher" "$stage/usr/bin/sett"
install -Dm644 "$app/share/applications/$app_id.desktop" "$stage/usr/share/applications/$app_id.desktop"
sed -i 's/^DBusActivatable=true$/DBusActivatable=false/' "$stage/usr/share/applications/$app_id.desktop"
install -Dm644 "$app/share/metainfo/$app_id.metainfo.xml" "$stage/usr/share/metainfo/$app_id.metainfo.xml"
install -Dm644 "$app/share/icons/hicolor/256x256/apps/$app_id.png" \
    "$stage/usr/share/icons/hicolor/256x256/apps/$app_id.png"
install -Dm644 "$src/COPYING" "$app/licenses/COPYING"
install -Dm644 "$src/COPYING.GPL-3" "$app/licenses/COPYING.GPL-3"
glib-compile-schemas --strict "$app/share/glib-2.0/schemas"
