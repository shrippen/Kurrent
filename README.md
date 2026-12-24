> **Note:** This is completely vibe coded from start to finish. This is simply something I wanted for myself but might as well share here.

<p align="center">
  <img src="icons/kurrent-mark.png" width="128" height="128" alt="Kurrent">
</p>

<h1 align="center">Kurrent</h1>

<p align="center">
  A KDE Plasma 6 task manager plasmoid powered by <strong>Akonadi</strong>, so it works with every account Akonadi supports.
</p>

<p align="center">
  <a href="https://github.com/shrippen/Kurrent/releases/tag/v0.9.0"><img alt="Version" src="https://img.shields.io/badge/version-0.9.0-e8dcc4?labelColor=1c1c20"></a>
  <img alt="Plasma 6" src="https://img.shields.io/badge/Plasma-6-3daee9?labelColor=1c1c20">
  <img alt="License" src="https://img.shields.io/badge/license-GPL--3.0--or--later-lightgrey?labelColor=1c1c20">
</p>

Inbox, Today, Scheduled, Projects, and Labels with a native Plasma / Kirigami UI. No separate login — Kurrent uses your existing KDE PIM setup.

## Prerequisites

- KDE Plasma 6
- Akonadi running with at least one configured resource that provides task (VTODO) collections, set up in KOrganizer or Merkuro

Only to build it yourself, on Arch Linux:

```bash
sudo pacman -S base-devel cmake extra-cmake-modules gettext qt6-base qt6-declarative \
    kcalendarcore ki18n kconfig knotifications kglobalaccel krunner kirigami \
    akonadi akonadi-calendar plasma-workspace
```

On Fedora:

```bash
sudo dnf install cmake extra-cmake-modules gcc-c++ gettext \
    qt6-qtbase-devel qt6-qtdeclarative-devel \
    kf6-kcalendarcore-devel kf6-ki18n-devel kf6-kconfig-devel \
    kf6-knotifications-devel kf6-kglobalaccel-devel kf6-krunner-devel \
    kf6-kirigami-devel kf6-kpackage akonadi-server-devel akonadi-calendar-devel \
    plasma-workspace
```

Without the KRunner package the build leaves out the KRunner entries. `./install.sh` also starts the widget once to test it and needs `plasma-sdk` for that; `SKIP_PLASMOIDVIEWER=1` leaves the test out.

## Set up your accounts

Kurrent works with whatever Akonadi supports. Configure your account in **KOrganizer** or **Merkuro**:

1. Add Calendar → choose a resource type for your account (for example a **DAV groupware resource**)
2. Enter the connection details for that resource
3. Enable task (VTODO) collections

Verify Akonadi is running:

```bash
akonadictl status
```

## Install

Until AUR and COPR packages exist, the supported install is this one-liner. It downloads the prebuilt plugin from the latest GitHub Release (plus the `.plasmoid` UI) into `~/.local`:

```bash
curl -fsSL https://github.com/shrippen/Kurrent/releases/latest/download/install-linux.sh | sudo bash
```

`sudo` is only for distro packages. The widget is installed as your user (`SUDO_USER`). Without sudo, use `bash <(curl -fsSL https://github.com/shrippen/Kurrent/releases/latest/download/install-linux.sh)` so a password prompt can use the terminal. Pin a release with `| bash -s -- --tag v0.3`. Compile instead of using the Arch-built `.so`: `| bash -s -- --from-source`.

The installer checks for **Plasma 6 / Qt 6 / KF6** before proceeding and exits if the desktop stack is too old. Package lists cover Arch, Fedora/RHEL, Debian/Ubuntu, and openSUSE; on other distros you get a warning and an interactive **Continue anyway?** prompt (skipped in CI or without a TTY).

### Immutable / atomic distros (Silverblue, Kinoite, MicroOS, …)

The one-liner uses the host package manager (`dnf`, `apt`, …). On **rpm-ostree** (Fedora Silverblue, Kinoite, Universal Blue, …) and **transactional** systems (openSUSE MicroOS, Aeon), that does not modify the running root — plain `sudo dnf install` inside the script will usually fail.

**Fedora Atomic:** layer dependencies with `rpm-ostree install …`, reboot, then re-run with `--no-deps` (add `--from-source` for a local build). Or run the installer inside **Toolbx/Distrobox**. Example runtime layer:

```bash
rpm-ostree install plasma-workspace kf6-kcalendarcore kf6-ki18n kf6-kconfig \
  kf6-knotifications kf6-kglobalaccel kf6-kirigami akonadi-server akonadi-calendar
# reboot, then:
curl -fsSL https://github.com/shrippen/Kurrent/releases/latest/download/install-linux.sh | bash -s -- --no-deps
```

**openSUSE MicroOS:** use `transactional-update pkg install …`, reboot, then `--no-deps` — or build inside Distrobox/Podman.

Kurrent itself installs under `~/.local`, which persists across reboots and container workflows. The installer detects immutable systems and prints these hints before asking **Continue on this immutable system anyway?**

From a git checkout (widget + Akonadi QML plugin):

```bash
./install.sh
```

Then add the **Kurrent** widget to your panel or desktop.

Each GitHub Release includes:

- a `.plasmoid` zip for the [KDE Store](https://store.kde.org/) (widget UI only)
- `kurrent-linux-x86_64.tar.gz` — compiled Akonadi QML plugin + plasmoid for `~/.local` (built on Arch Linux)
- `install-linux.sh` — the one-liner above

```bash
kpackagetool6 -t Plasma/Applet -i io.github.shrippen.Kurrent-X.Y.Z.plasmoid
```

The Akonadi backend is a compiled QML plugin. The `.plasmoid` from the KDE Store is only the widget UI — if you install that alone, Kurrent shows how to get the plugin instead of a QML error. Full task access needs the one-liner, `./install.sh`, or a distro package so `libkurrentplugin.so` is on the QML import path. The prebuilt tarball is linked against Arch’s Plasma 6 / KDE PIM; on other distros the installer falls back to compiling from source.

## Update check

The prebuilt widget from the GitHub release (what the one-liner above installs, unless it has to compile) says when a newer release exists. At most once a day it fetches `https://shrippen.github.io/versions.json` (without a network it tries again an hour later): a plain GET without parameters or cookies, nothing about you or your tasks. The server sees what any web request shows, such as the IP address. It downloads and installs nothing.

Switch it off under **Configure Kurrent → General → Check for a newer release**.

The KDE Store `.plasmoid`, distribution packages and builds from source (`./install.sh`, `--from-source`, the one-liner's fallback) have no update check.

## Features

Which tasks (sidebar): Inbox, Today, Overdue, Tomorrow, Scheduled, Anytime, Recurring, Unlabeled, Completed and more, plus projects, labels, priorities and your own Smart Views.

How they are shown (buttons at the top):

| View | Shows |
|---|---|
| **List** | tasks and subtasks, grouped and sorted; an inspector beside it when there is room |
| **Kanban** | columns by status, label, project, priority, due date and more; drag a card to change it |
| **Swimlanes** | a matrix: projects, labels, priorities or parent tasks as rows, time as columns; drag a card to move it |
| **Project plan** | a matrix of projects and time periods with the number of tasks in each cell |
| **Heatmap** | how many tasks are due, or were done, on each day |
| **Agenda** | day, week and month with your calendar events; drag a task onto an hour or a day |

Or the layout **Focus** (General → Layout) instead: one column with Now, Soon and Someday.

And:

- Panel and desktop widget (compact icon + full view), with shared settings
- Quick Add: `Bins every Monday 18:00 !high #home @Household` reads date, time, repetition, priority, label and project, in English and your own language
- Command palette (Ctrl+K): add a task or find one from any view
- Morning summary: a notification with what is due today and overdue
- Create, edit, complete and delete tasks; subtasks, reminders, undo, changing several tasks at once
- Works with the tasks of your existing accounts; a task changed in two places at once asks which version to keep
- KRunner: `task Buy milk` adds or searches, `task today` opens a view
- Keyboard and screen reader support; German, Spanish, French, Japanese, Chinese and English
- Plasma style by default, "Kante" as an option
- Terminal client `kurrent-tui`: Now / Soon / Someday, Quick Add, search, overdue triage (needs a running Akonadi session)

## Roadmap

Toward 1.0: distribution packages (AUR + COPR, then OBS / Debian if cheap) and the remaining gaps. Open work is tracked as issues on Gitea; lasting decisions: [ENTSCHEIDUNGEN.md](ENTSCHEIDUNGEN.md) (German).

## Configuration

Right-click the widget → **Configure Kurrent**:

- Layout (Classic or Focus), default view, default project for new tasks, completed tasks
- Appearance: style, blur; sidebar: sections, row size
- Notifications: reminders, quiet hours, morning summary
- Task rows, click action, sort order, Smart Views and the other views
- Which calendars, projects and labels are shown

Settings are stored in `~/.config/io.github.shrippen.Kurrent/kurrentrc` and apply to every Kurrent instance.

## Uninstall

From a git checkout (clone it first if you installed with the one-liner):

```bash
./uninstall.sh             # --dry-run only lists what it would remove
```

## Development

```bash
cmake -S . -B build -DCMAKE_INSTALL_PREFIX=$HOME/.local \
    -DKDE_INSTALL_USE_QT_SYS_PATHS=ON -DKURRENT_DEV_BUILD=ON
cmake --build build
cmake --install build
kpackagetool6 -t Plasma/Applet -i plasmoid/io.github.shrippen.Kurrent
```

`./install.sh` builds, runs the unit and smoke tests, installs and restarts plasmashell. `tests/screenshot.sh [OUT_DIR]` renders the widget offscreen to PNGs. Code layout: [ARCHITECTURE.md](ARCHITECTURE.md), UI: [Design.md](Design.md).

`./install.sh` keeps the developer build label (`Build N`) on. Release builds default `KURRENT_DEV_BUILD` to off.

Regenerate translations after UI string changes:

```bash
python3 po/generate_po.py
```

## License

GPL-3.0-or-later. See [LICENSE](LICENSE).
