#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

if [[ $# != 3 ]]; then
    printf 'Usage: %s APP_STAGING_DIRECTORY GLIB_LIBRARY_DIRECTORY OUTPUT.flatpak\n' "$0" >&2
    exit 2
fi

app_id=io.github.paullinux_gn.Sett
runtime=org.gnome.Platform
sdk=org.gnome.Sdk
runtime_branch=51
app_branch=test
staged_app=$(realpath "$1")
glib_libraries=$(realpath "$2")
output=$(realpath -m "$3")
runtime_files="$(flatpak info --show-location "$runtime//$runtime_branch")/files"
build_dir=$(mktemp -d)
trap 'rm -rf -- "$build_dir"' EXIT

test -x "$staged_app/bin/sett"
mkdir -p "$(dirname "$output")"
flatpak build-init "$build_dir/app" "$app_id" "$sdk" "$runtime" "$runtime_branch"
files="$build_dir/app/files"
cp -a "$staged_app/." "$files/"
mkdir -p "$files/lib/gio/modules"
cp -L /usr/lib/gio/modules/libdconfsettings.so "$files/lib/gio/modules/"
if command -v tecla >/dev/null; then
    cp -L "$(command -v tecla)" "$files/bin/tecla"
fi

while read -r library; do
    cp -L "$glib_libraries/$library" "$files/lib/$library"
done < <(find "$glib_libraries" -maxdepth 1 -type l -name 'lib*.so.0' -printf '%f\n')

# A local test build uses the host's linked libraries where GNOME Platform does
# not supply the SONAME. Keep the Platform's libc, GTK, and graphics stack.
linked_libraries="$build_dir/linked-libraries"
LD_LIBRARY_PATH="$glib_libraries" ldd "$files/bin/sett" "$files/lib/gio/modules/libdconfsettings.so" > "$linked_libraries"
if [[ -x "$files/bin/tecla" ]]; then
    LD_LIBRARY_PATH="$glib_libraries" ldd "$files/bin/tecla" >> "$linked_libraries"
fi
if awk '/=> not found/ { print; missing = 1 } END { exit !missing }' "$linked_libraries"; then
    exit 1
fi
while read -r library path; do
    if [[ -e "$files/lib/$library" ||
          -e "$runtime_files/lib/$library" ||
          -e "$runtime_files/lib/x86_64-linux-gnu/$library" ]]; then
        continue
    fi
    cp -L "$path" "$files/lib/$library"
done < <(awk '$1 ~ /^lib[^/]*\.so/ && $2 == "=>" && $3 ~ /^\// { print $1, $3 }' "$linked_libraries" | sort -u)

host_schemas=/usr/share/glib-2.0/schemas
app_schemas="$files/share/glib-2.0/schemas"
cp "$host_schemas"/org.gnome.mutter*.xml \
   "$host_schemas"/org.gnome.settings-daemon*.xml \
   "$host_schemas"/org.gnome.shell.gschema.xml \
   "$host_schemas"/org.freedesktop.ColorHelper.gschema.xml "$app_schemas/"
glib-compile-schemas --strict "$app_schemas"
gio-querymodules "$files/lib/gio/modules"

flatpak build-finish "$build_dir/app" --command=sett \
    --socket=wayland --socket=fallback-x11 --socket=pulseaudio --socket=cups \
    --share=ipc --share=network --device=dri \
    --env=LD_LIBRARY_PATH=/app/lib \
    --env=GIO_EXTRA_MODULES=/app/lib/gio/modules \
    --env=GSETTINGS_BACKEND=dconf --env=DCONF_USER_CONFIG_DIR=.config/dconf \
    --filesystem=xdg-run/dconf --filesystem=xdg-config/dconf:ro \
    --filesystem=host-os:ro --filesystem=xdg-pictures:ro --filesystem=xdg-config/background:ro \
    --filesystem=xdg-data/themes:ro --filesystem=~/.themes:ro --filesystem=~/.icons:ro \
    --talk-name=ca.desrt.dconf --talk-name=org.freedesktop.impl.portal.PermissionStore \
    --talk-name=org.gnome.Mutter.* --talk-name=org.gnome.Shell --talk-name=org.gnome.Shell.* \
    --talk-name=org.gnome.SettingsDaemon.* --talk-name=org.gnome.SessionManager \
    --talk-name=org.gnome.OnlineAccounts --talk-name=org.gnome.RemoteDesktop \
    --system-talk-name=org.freedesktop.NetworkManager --system-talk-name=org.freedesktop.ModemManager1 \
    --system-talk-name=org.freedesktop.UPower --system-talk-name=org.freedesktop.UPower.PowerProfiles \
    --system-talk-name=org.freedesktop.Accounts --system-talk-name=org.freedesktop.login1 \
    --system-talk-name=org.freedesktop.hostname1 --system-talk-name=org.freedesktop.locale1 \
    --system-talk-name=org.freedesktop.timedate1 --system-talk-name=org.freedesktop.ColorManager \
    --system-talk-name=org.freedesktop.PolicyKit1 --system-talk-name=org.freedesktop.GeoClue2 \
    --system-talk-name=org.bluez --system-talk-name=net.hadess.SensorProxy --system-talk-name=org.freedesktop.fwupd

flatpak build-export "$build_dir/repo" "$build_dir/app" "$app_branch"
flatpak build-bundle --runtime-repo=https://flathub.org/repo/flathub.flatpakrepo "$build_dir/repo" "$output" "$app_id" "$app_branch"
