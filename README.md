# Cutelicious Apps

Light apps for LXQt and Lubuntu, written in C++ and Qt 6:

- **Cutelicious Updater** shows and installs software updates.
- **Cutelicious Software** finds, installs and removes apps.

Part of [Cutelicious](https://github.com/KellerKev/lxqt-cutelicious), a calm look for LXQt.
The look follows [DESIGN.md](DESIGN.md), and the shared components are in `ui/`.

## Cutelicious Updater

Shows which software updates are available on Lubuntu and installs them. "Check again"
downloads fresh package lists.

**Early version.** Installing is tested against a pretend PackageKit, but not yet with
real updates. `apt` works as always if something goes wrong.

The PackageKit service does the work, so the app itself never runs as root:

- **Password:** the system decides. On Ubuntu, administrators sitting at the computer
  install signed updates without one; everyone else gets the desktop's password dialog.
- **Nothing is removed unasked:** a trial run comes first. If an update would remove
  software, the app lists it and asks.
- **Held-back updates** are shown but not installed.
- **Cancel** works until the download is done. After that PackageKit finishes the
  installation, even if the window is closed.
- **Settings files you changed** are kept when an update brings a new version of them.

| Updates | Installing, dark mode |
| --- | --- |
| ![List of available updates](screenshots/updates.png) | ![Download progress](screenshots/installing-dark.png) |

## Cutelicious Software

Finds, installs and removes apps: a light alternative to Discover.
On a laptop with 4 GB it takes about 140 MB of memory, where Discover takes 340.

- It reads the AppStream data that `apt` downloads anyway, so searching works offline.
- Before removing anything it lists all that would go, and warns if other software needs it.
- **Snaps** are included: installed ones are in the list, others appear when you search.
  For that your search words go to the Snap Store. Everything else works without it, and
  without snapd.
- Each snap says whether the store has verified its developer. Before installing one that
  runs without a sandbox, the app explains that and asks. Snaps update by themselves.
- Flatpaks and apps from other sources are not included, and there are no screenshots or
  reviews.

**Early version.** Installing from the Ubuntu archive has been tried for real. Installing
and removing snaps is tested against a pretend snapd only.

| Search | App, dark mode |
| --- | --- |
| ![Search results](screenshots/software-search.png) | ![Page of an app](screenshots/software-app-dark.png) |

Run `build/cutelicious-software`, or with `--demo list` (or `app`, `confirm`, `snap`,
`classic`, `installing`).

## Build

    sudo apt install g++ cmake ninja-build qt6-base-dev qt6-declarative-dev qt6-tools-dev \
        qt6-l10n-tools libpackagekitqt6-dev libappstreamqt-dev qml6-module-qtquick qml6-module-qtquick-templates \
        qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qttest
    cmake -S . -B build -G Ninja
    cmake --build build
    ctest --test-dir build --output-on-failure

Then run `build/cutelicious-updater`. Useful options:

- `--demo updates` shows made-up data, and its install button only pretends. Other
  screens: `none`, `error`, `busy`, `confirm`, `installing`, `installed`, `installerror`
- `--light`, `--dark` ignore the desktop's setting

To add both to the app menu for your user only: `cmake --install build --prefix ~/.local`.
To remove them, delete `cutelicious-updater` and `cutelicious-software` from `~/.local/bin`,
and their `.desktop` files from `~/.local/share/applications`.

## Layout

| Folder | What |
| --- | --- |
| `ui/` | `Cutelicious.Ui`: theme and shared components |
| `src/` | Update sources and the list model |
| `app/` | The updater's window |
| `software/` | Cutelicious Software |
| `i18n/` | German and Dutch |
| `tests/` | Model, contrast, button and window tests, and installing with a pretend snapd and PackageKit (needs `python3-gi`) |

After changing texts: `cmake --build build --target update_translations` and
`update_software_translations`.

## License

Copyright 2026 Kevin Keller. Licensed under the [Apache License 2.0](LICENSE).
