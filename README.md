# Cutelicious Apps

Light apps for LXQt and Lubuntu, written in C++ and Qt 6:

- **Cutelicious Updater** shows and installs software updates.
- **Cutelicious Software** finds, installs and removes apps.
- **Cutelicious Lock Screen** shows your wallpaper, a clock and the date while locked.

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

**Early version.** Installing an app from the Ubuntu archive, and installing and removing a
snap, have been tried for real.

| Search | App, dark mode |
| --- | --- |
| ![Search results](screenshots/software-search.png) | ![Page of an app](screenshots/software-app-dark.png) |

Run `build/cutelicious-software`, or with `--demo list` (or `app`, `confirm`, `snap`,
`classic`, `installing`).

## Cutelicious Lock Screen

Your wallpaper with a clock and the date, in place of XScreenSaver. For X11 only.

[xsecurelock](https://github.com/google/xsecurelock) does the locking and checks the password;
this project only draws the background. If the background crashes, the screen stays locked.

- It locks after 10 minutes without input, before sleep, and when you ask for it.
- Programs such as video players can keep the screen from locking by itself, through
  `org.freedesktop.ScreenSaver`.
- The display stays lit while locked.
- The password box is xsecurelock's own, so its text is not translated.

**Early version.** Locking, unlocking and closing the lid have been tried on one laptop.
There are no automated tests for it yet.

To set it up, build and install as described below, then:

    sudo apt install xsecurelock xss-lock
    mkdir -p ~/.config/autostart
    sed "s|^Exec=|Exec=$HOME/.local/bin/|" lock/cutelicious-lock.desktop \
        > ~/.config/autostart/cutelicious-lock.desktop
    printf '[Desktop Entry]\nType=Application\nName=XScreenSaver\nHidden=true\n' \
        > ~/.config/autostart/lxqt-xscreensaver-autostart.desktop

The last command stops XScreenSaver from starting at login. Then:

1. In `~/.config/lxqt/session.conf`, under `[General]`, set `lock_command` to the full path
   of `cutelicious-lock`, for example `/home/you/.local/bin/cutelicious-lock`.
2. In LXQt's shortcut settings, give Ctrl+Alt+L the same command.
3. Log out and in.

To change the 10 minutes, edit `idle` in `cutelicious-lock`. To go back to XScreenSaver, delete
the two files in `~/.config/autostart`, remove `lock_command`, set the shortcut back to
`xdg-screensaver lock`, and log out and in.

If you ever cannot unlock, press Ctrl+Alt+F3, log in and run `pkill xsecurelock`. Then go back
to the desktop, usually with Ctrl+Alt+F1 or F2.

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

To install for your user only: `cmake --install build --prefix ~/.local`. This adds the updater
and Software to the app menu. The lock screen stays off until you set it up as above.
To remove everything, first go back to XScreenSaver if you set up the lock screen. Then delete
the programs starting with `cutelicious-` from `~/.local/bin`, and the apps' `.desktop` files from `~/.local/share/applications`.

## Layout

| Folder | What |
| --- | --- |
| `ui/` | `Cutelicious.Ui`: theme and shared components |
| `src/` | Update sources and the list model |
| `app/` | The updater's window |
| `software/` | Cutelicious Software |
| `lock/` | Cutelicious Lock Screen |
| `i18n/` | German and Dutch |
| `tests/` | Model, contrast, button and window tests, and installing with a pretend snapd and PackageKit (needs `python3-gi`) |

After changing texts: `cmake --build build --target update_translations` and
`update_software_translations`.

## License

Copyright 2026 Kevin Keller. Licensed under the [Apache License 2.0](LICENSE).
