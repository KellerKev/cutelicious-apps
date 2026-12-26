# Cutelicious Updater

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

Part of [Cutelicious](https://github.com/KellerKev/lxqt-cutelicious), a calm look for LXQt.
The look follows [DESIGN.md](DESIGN.md), and the shared components are in `ui/`.

## Build

    sudo apt install g++ cmake ninja-build qt6-base-dev qt6-declarative-dev qt6-tools-dev \
        qt6-l10n-tools libpackagekitqt6-dev qml6-module-qtquick qml6-module-qtquick-templates \
        qml6-module-qtquick-layouts qml6-module-qtquick-window qml6-module-qttest
    cmake -S . -B build -G Ninja
    cmake --build build
    ctest --test-dir build --output-on-failure

Then run `build/cutelicious-updater`. Useful options:

- `--demo updates` shows made-up data, and its install button only pretends. Other
  screens: `none`, `error`, `busy`, `confirm`, `installing`, `installed`, `installerror`
- `--light`, `--dark` ignore the desktop's setting

To add it to the app menu for your user only: `cmake --install build --prefix ~/.local`.
To remove it, delete `~/.local/bin/cutelicious-updater` and
`~/.local/share/applications/cutelicious-updater.desktop`.

## Layout

| Folder | What |
| --- | --- |
| `ui/` | `Cutelicious.Ui`: theme and shared components |
| `src/` | Update sources and the list model |
| `app/` | The window |
| `i18n/` | German and Dutch |
| `tests/` | Model, contrast, button and window tests, and installing with a pretend PackageKit (needs `python3-gi`) |

After changing texts: `cmake --build build --target update_translations`.

## License

Copyright 2026 Kevin Keller. Licensed under the [Apache License 2.0](LICENSE).
