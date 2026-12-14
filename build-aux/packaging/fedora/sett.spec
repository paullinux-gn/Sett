Name:           sett
Version:        0.1.1
Release:        1%{?dist}
Summary:        Extended settings for the GNOME desktop
License:        GPL-3.0-or-later
URL:            https://github.com/paullinux-gn/Sett
# Prepared source archive includes the volume-control submodule.
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  blueprint-compiler
BuildRequires:  gcc
BuildRequires:  gcc-c++
BuildRequires:  gettext
BuildRequires:  git
BuildRequires:  meson
BuildRequires:  ninja-build
BuildRequires:  python3
BuildRequires:  tecla
BuildRequires:  pkgconfig(accountsservice) >= 26.27.3
BuildRequires:  pkgconfig(colord)
BuildRequires:  pkgconfig(colord-gtk4)
BuildRequires:  pkgconfig(cups)
BuildRequires:  pkgconfig(epoxy)
BuildRequires:  pkgconfig(fontconfig)
BuildRequires:  pkgconfig(gcr-4)
BuildRequires:  pkgconfig(glib-2.0) >= 2.90
BuildRequires:  pkgconfig(gnome-bg-4)
BuildRequires:  pkgconfig(gnome-bluetooth-ui-3.0)
BuildRequires:  pkgconfig(gnome-desktop-4) >= 51
BuildRequires:  pkgconfig(gnome-qr-gtk-4)
BuildRequires:  pkgconfig(gnome-settings-daemon)
BuildRequires:  pkgconfig(gnutls)
BuildRequires:  pkgconfig(goa-1.0)
BuildRequires:  pkgconfig(goa-backend-1.0)
BuildRequires:  pkgconfig(gsettings-desktop-schemas) >= 51
BuildRequires:  pkgconfig(gsound)
BuildRequires:  pkgconfig(gtk4) >= 4.23
BuildRequires:  pkgconfig(gudev-1.0)
BuildRequires:  pkgconfig(ibus-1.0)
BuildRequires:  pkgconfig(json-glib-1.0)
BuildRequires:  pkgconfig(libadwaita-1)
BuildRequires:  pkgconfig(libgtop-2.0)
BuildRequires:  pkgconfig(libnm)
BuildRequires:  pkgconfig(libnma-gtk4)
BuildRequires:  pkgconfig(libpulse)
BuildRequires:  pkgconfig(libpulse-mainloop-glib)
BuildRequires:  pkgconfig(libsecret-1)
BuildRequires:  pkgconfig(libsoup-3.0)
BuildRequires:  pkgconfig(libwacom)
BuildRequires:  pkgconfig(libxml-2.0)
BuildRequires:  pkgconfig(mm-glib)
BuildRequires:  pkgconfig(polkit-gobject-1)
BuildRequires:  pkgconfig(pwquality)
BuildRequires:  pkgconfig(smbclient)
BuildRequires:  pkgconfig(upower-glib) >= 1.90.6
BuildRequires:  pkgconfig(x11)
BuildRequires:  pkgconfig(xi)
BuildRequires:  pkgconfig(xkbcommon)
Requires:       dconf
Requires:       gnome-settings-daemon
Requires:       gsettings-desktop-schemas >= 51
Requires:       tecla
Requires:       upower
Recommends:     gnome-shell
Recommends:     NetworkManager
Recommends:     ModemManager

%description
Sett brings familiar GNOME settings and extra desktop controls together
in a standalone application.

%prep
%autosetup

%build
meson setup build --buildtype=release --prefix=/usr/lib/sett --libdir=lib
meson compile -C build

%install
bash build-aux/packaging/stage-native.sh build "%{buildroot}"

%check
meson test -C build --no-rebuild --print-errorlogs

%files
%license COPYING COPYING.GPL-3
/usr/bin/sett
/usr/lib/sett/
%{_datadir}/applications/io.github.paullinux_gn.Sett.desktop
%{_datadir}/metainfo/io.github.paullinux_gn.Sett.metainfo.xml
%{_datadir}/icons/hicolor/256x256/apps/io.github.paullinux_gn.Sett.png
