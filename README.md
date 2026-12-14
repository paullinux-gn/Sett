# Sett

Sett is an extended settings app for GNOME. It brings familiar GNOME Settings panels and extra desktop controls inspired by Refine into one application, with a Phayndr-inspired sidebar and a blurred header that stays in place as you scroll.

## Install

The [native preview](https://github.com/paullinux-gn/Sett/releases/tag/native-v0.1.1) provides packages for Arch Linux and CachyOS, Debian sid, and Fedora 45. Choose the package for your distribution if you want Sett to discover host applications outside the Flatpak sandbox.

Download the **x86_64 Flatpak** from [GitHub Releases](https://github.com/paullinux-gn/Sett/releases/latest). Open the downloaded bundle in a Flatpak-capable software centre, or run these commands from the download folder.

```sh
flatpak install --user --bundle ./Sett-0.1.0-x86_64.flatpak
flatpak run io.github.paullinux_gn.Sett
```

Sett installs alongside GNOME Settings and Refine. It changes live GNOME settings. This first release targets a GNOME desktop session and uses the GNOME 51 Flatpak runtime. Hardware controls depend on the host's devices and services, and some administrative actions may still need the host's Settings app.

## What’s inside

- **Appearance** brings themes, fonts, text scaling, window button layout, accents, and the system wallpaper collection together.
- **Sound** uses segmented input and output sliders and lets you set the step for volume keys.
- **Multitasking** offers visual controls for workspace behaviour across displays.
- **Displays, Wi-Fi, and Power** include Night Light in Displays, saved and nearby Wi-Fi networks in one list, and segmented controls for battery level and power-saving delays.
- **Sett’s own interface** can be themed from the sidebar menu.

## Screenshots

### Appearance

![Sett Appearance with accent colours, themes and font controls](docs/screenshots/appearance.png)

### Sound

![Sett Sound with segmented input and output volume sliders](docs/screenshots/sound.png)

### Multitasking

![Sett Multitasking in dark mode with visual workspace controls](docs/screenshots/multitasking.png)

## Source and credits

Sett is based on [GNOME Settings](https://gitlab.gnome.org/GNOME/gnome-control-center), with extra controls inspired by [Refine](https://gitlab.gnome.org/TheEvilSkeleton/Refine) and interface design inspired by [Phayndr](https://github.com/paullinux-gn/Phayndr). The original commit history and source-file license notices are preserved.

The source uses Meson and Ninja. Clone with `--recurse-submodules` to fetch the volume-control submodule. The [Flatpak packaging script](build-aux/flatpak/package-test.sh) takes a staged Sett installation and its GLib library directory.

Report Sett issues in the [GitHub issue tracker](https://github.com/paullinux-gn/Sett/issues).

See [GPL version 3](COPYING.GPL-3) for the Sett additions and [the upstream license text](COPYING) for GNOME Settings. Individual files carry their applicable license notices.
