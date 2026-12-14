# Native packages for Sett

Sett can distribute Arch, Debian, and RPM packages from the same Git tag. Each package needs a build and install test on the distribution named in its download. The existing per-user native build proves the Applications pane can discover host apps. It uses development libraries and a private install prefix specific to the machine on which it was built.

## Native package layout

The packaging script installs the Meson output below `/usr/lib/sett` and exposes Sett’s launcher, desktop file, icon, and AppStream metadata at their standard paths. It leaves inherited GNOME Settings policies and resources in the private tree. The launcher adds that tree to Sett’s data search path for its own process.

The packages use the system GLib and depend on the distribution's dconf backend. If you run Sett with a private GLib in a local development build, add the system GIO module directory to the launcher's environment. Run `pkg-config` against the system GLib when resolving the directory.

```sh
system_gio_modules=$(pkg-config --variable=giomoduledir gio-2.0)
export GIO_EXTRA_MODULES="$system_gio_modules${GIO_EXTRA_MODULES:+:$GIO_EXTRA_MODULES}"
```

The native build accepts system GLib 2.90. The terminal intent picker is available with GLib 2.91 or later. GTK 4.23, GNOME Desktop 51 alpha, and GNOME desktop schemas 51 beta remain required. Debian 13 stable ships GTK 4.18, so use sid for the first Debian build. [Debian GTK packages](https://packages.debian.org/trixie/amd64/libgtk-4-dev), [Debian sid GTK](https://packages.debian.org/sid/libgtk-4-dev), [Fedora GLib packages](https://packages.fedoraproject.org/pkgs/glib2/glib2/)

## Build one package per target

| Format | Build recipe | Clean build target | User install command |
| --- | --- | --- | --- |
| Arch `.pkg.tar.zst` | `PKGBUILD` with Meson build, test and staged install functions | Arch x86_64 clean chroot. Smoke-test on CachyOS too. | `sudo pacman -U ./sett-<version>-<release>-x86_64.pkg.tar.zst` |
| Debian `.deb` | `debian/control`, `debian/rules`, `debian/changelog` and `debian/copyright` using debhelper's Meson build system | `sbuild` with the selected Debian suite on amd64 | `sudo apt install ./sett_<version>-<release>_amd64.deb` |
| Fedora `.rpm` | `sett.spec` with Meson macros, build requirements, test phase and explicit file list | Fedora Mock chroot for the selected Fedora release on x86_64 | `sudo dnf install ./sett-<version>-<release>.fc<N>.x86_64.rpm` |

Resolve dependencies in each target's package manager. Generate Debian shared-library dependencies with `dh_shlibdeps`, use RPM's ELF dependency generation, and declare Arch runtime packages in `depends`. Declare required GNOME runtime services separately from library dependencies. Build from the same pinned source, including the volume-control submodule and pinned Meson dependencies. [Arch Meson packaging](https://wiki.archlinux.org/title/Meson_package_guidelines), [Debian Maintainer’s Guide](https://www.debian.org/doc/manuals/debmake-doc/), [Fedora Mock](https://github.com/rpm-software-management/mock)

## Run the package builds

The recipes are in [Arch](../build-aux/packaging/arch/PKGBUILD), [Debian](../build-aux/packaging/debian), and [Fedora](../build-aux/packaging/fedora/sett.spec). The [Native packages workflow](../.github/workflows/native-packages.yml) runs them in target containers and uploads the verified packages and checksums as workflow artifacts. Build artifacts can be promoted to GitHub Releases after desktop testing.

For a local Arch build, install the dependencies listed in the recipe and populate the source submodules. Run this from the Sett checkout.

```sh
git submodule update --init --recursive
export SETT_SOURCE_DIR="$PWD"
cd build-aux/packaging/arch
makepkg
```

## Verify and publish

1. Build and stage the package in its clean environment. Run `meson test` and check for package paths already present on a fresh GNOME target before installing Sett there.

   ```sh
   python3 build-aux/packaging/check-file-collisions.py ./package-root --against /path/to/clean-gnome-root
   ```

2. Test installation, upgrade and removal using the target package manager. Open Sett from the launcher and check that Applications lists native apps and any installed Flatpaks. Verify that Sett's schemas load and GNOME Settings still opens after Sett is installed and after it is removed.
3. Once a target passes, run the same recipe in a GitHub Actions matrix triggered by a release tag. Keep the packaging jobs read-only and use a separate publish job to attach the validated artifacts and SHA-256 checksums to the GitHub release. Label every download by distribution release and architecture. Use a clean build for each Debian or RPM target added later. [GitHub Actions matrices](https://docs.github.com/en/actions/how-tos/write-workflows/choose-what-workflows-do/run-job-variations)
4. Start with one-off GitHub downloads. Add signed pacman, APT, and DNF repositories later if Sett needs package-manager updates.

The [native preview](https://github.com/paullinux-gn/Sett/releases/tag/native-v0.1.0) includes the three packages from the [validated build](https://github.com/paullinux-gn/Sett/actions/runs/49323264460). All three passed installation, reinstallation, and removal with GNOME Settings installed in the target containers. The Arch package also passed an Applications-pane check on the CachyOS desktop.
