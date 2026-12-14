#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

src=$(pwd -P)
artifacts="$src/artifacts"
mkdir -p "$artifacts"

case "${1:-}" in
    arch)
        # Read dependencies from the recipe before running makepkg as a non-root user.
        cd build-aux/packaging/arch
        . ./PKGBUILD
        pacman --noconfirm --needed -S "${depends[@]}" "${makedepends[@]}" gnome-control-center
        useradd --create-home builder
        chown -R builder "$src"
        runuser -u builder -- env SETT_SOURCE_DIR="$src" PKGDEST="$artifacts" makepkg
        package=("$artifacts"/sett-*.pkg.tar.zst)
        mkdir -p "$artifacts/stage"
        bsdtar -xf "${package[0]}" -C "$artifacts/stage" usr
        python3 "$src/build-aux/packaging/check-file-collisions.py" "$artifacts/stage" --against /
        pacman -U --noconfirm "${package[0]}"
        sett --version
        pacman -U --noconfirm "${package[0]}"
        pacman -R --noconfirm sett
        test -x /usr/bin/gnome-control-center
        ;;
    debian-sid)
        export DEBIAN_FRONTEND=noninteractive
        apt-get install -y --no-install-recommends devscripts equivs build-essential gnome-control-center
        cp -a build-aux/packaging/debian debian
        mk-build-deps --install --remove --tool 'apt-get -y --no-install-recommends' debian/control
        meson subprojects download libgxdp
        dpkg-buildpackage -b -us -uc
        package=(../sett_*_amd64.deb)
        mkdir -p "$artifacts/stage"
        dpkg-deb -x "${package[0]}" "$artifacts/stage"
        python3 build-aux/packaging/check-file-collisions.py "$artifacts/stage" --against /
        apt-get install -y "${package[0]}"
        sett --version
        apt-get install -y --reinstall "${package[0]}"
        apt-get remove -y sett
        test -x /usr/bin/gnome-control-center
        cp "${package[0]}" "$artifacts/"
        ;;
    fedora-45)
        dnf -y install dnf-plugins-core rpm-build gnome-control-center
        spec="$src/build-aux/packaging/fedora/sett.spec"
        dnf -y builddep "$spec"
        topdir=$(mktemp -d)
        mkdir -p "$topdir/SOURCES"
        version=$(rpmspec -q --srpm --qf '%{version}' "$spec")
        git -c safe.directory="$src" archive --prefix="sett-$version/" HEAD > "$topdir/source.tar"
        git -c safe.directory="$src/subprojects/gvc" -C subprojects/gvc archive --prefix="sett-$version/subprojects/gvc/" HEAD > "$topdir/gvc.tar"
        tar --concatenate --file="$topdir/source.tar" "$topdir/gvc.tar"
        gzip -c "$topdir/source.tar" > "$topdir/SOURCES/sett-$version.tar.gz"
        rpmbuild -bb --define "_topdir $topdir" "$spec"
        package=("$topdir"/RPMS/x86_64/sett-"$version"-*.rpm)
        # RPM rejects file ownership conflicts during the transaction.
        dnf -y install "${package[0]}"
        sett --version
        rpm -U --replacepkgs --nosignature "${package[0]}"
        dnf -y remove sett
        test -x /usr/bin/gnome-control-center
        cp "${package[0]}" "$artifacts/"
        ;;
    *)
        printf 'Usage: %s arch|debian-sid|fedora-45\n' "$0" >&2
        exit 2
        ;;
esac

cd "$artifacts"
shopt -s nullglob
packages=(*.pkg.tar.zst *.deb *.rpm)
sha256sum -- "${packages[@]}" > SHA256SUMS
