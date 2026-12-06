# Strata

Strata is a Wayland desktop companion and live layer visualizer for ergonomic mechanical keyboards, including the ZMK Eyelash Corne, ZSA Voyager, and TwinDial 25.

This repository builds the Qt desktop app (`strata`), the user daemon (`stratad`), and the command-line client (`strata-cli`). The desktop app and CLI use the same session D-Bus service, `io.github.lebedenko.Strata`. The CLI can query the daemon with the app closed.

---

## Features

- **Live Layer Visualizer**: Real-time layer switching indicator and interactive keycap map highlighting active and secondary behaviors (Home-Row Mods, Layer Taps, Media, Navigation).
- **Authentic Split Layout**: Column-staggered geometry for Eyelash Corne (6×3 split + 3 thumb keys per side + center 5-way navigation cluster).
- **Wayland Native & Dark/Light Adaptive**: Automatically adapts to system dark or light palette using standard Qt theming (no hardcoded styles).
- **StatusNotifierItem Tray Icon**: Seamlessly integrates into Waybar, Sway, Hyprland, and KDE status trays.
- **Desktop Notifications**: Instant, unobtrusive toast notifications on layer change and device attach/detach via `org.freedesktop.Notifications`.
- **User Configuration**: Settings persisted in `~/.config/strata/config.toml` via `tomlplusplus`.
- **Minimized Autostart**: Supports launching with `--minimized` on user login.

---

## Build & Installation

### Requirements

- Linux, a C++23 compiler (GCC 14+ or Clang 18+), CMake 3.25+, Ninja, and pkg-config
- Backend development dependencies for `libsystemd`, `libudev`, `libcurl`, and `nlohmann_json`
- For the desktop app, Qt 6.5+ (Core, Gui, Quick, Qml, Widgets, DBus, Svg) and `tomlplusplus`
- For desktop tests, `dbus-run-session`. For the Taskfile commands, the `task` runner

### Local install

```bash
task build             # Build all three binaries
task test              # Run all seven tests
task install-service   # Install all three binaries, desktop files, and service files
systemctl --user enable --now stratad.service
strata-cli status
strata                 # Use --minimized to start in the tray
```

`task install-service` installs binaries to `~/.local/bin`, installs the user unit and session D-Bus activation file, and uses sudo to install and reload the udev rules. Enable the service explicitly for startup at login. Use `task install` to install only the desktop app and its launcher and icon.

To upgrade an existing local install, quit the desktop app, run `task install-service` from this repository, and run `systemctl --user restart stratad.service` if the daemon was already running. If started manually, stop the old foreground daemon before starting the new one. The installer replaces the old local binaries and service files in place. It retains `~/.config/strata/config.toml` and cached keymaps in `~/.cache/strata/keymaps`.

### CMake builds and package installs

```bash
cmake -S . -B build/package -G Ninja -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build/package
ctest --test-dir build/package --output-on-failure
DESTDIR="$PWD/build/stage" cmake --install build/package
```

Set the final prefix and binary directory when configuring. The systemd user unit and D-Bus activation file embed the configured binary path. `DESTDIR` stages the files under a temporary root without changing their runtime paths.

For a Qt-free build, configure a separate directory with `-DBUILD_DESKTOP_APP=OFF`. Build and run CTest there to verify the daemon and CLI with the three backend tests.

---

The tray uses StatusNotifierItem (SNI) exclusively; XEmbed-only panels are not supported. Qt Widgets remains required for the local context menu. Minimized startup and close-to-tray require an enabled tray and successful local D-Bus registration. If registration fails, the window stays accessible. Disabling the tray while the window is hidden shows it again; closing with no usable tray exits normally. The app may start hidden before a panel watcher appears and registers with it when it becomes available.

## Configuration (`~/.config/strata/config.toml`)

```toml
[general]
start_minimized = false
show_tray_icon = true

[notifications]
enabled = true
show_layer_changes = true
timeout_ms = 1500

[visualizer]
window_width = 980
window_height = 520
show_key_positions = false
```

## Quality checks

Run `task check-lvl1` locally, `task check-lvl2` for CI analysis, or
`task check-lvl3` for nightly diagnostics. Levels are cumulative;
individual tools use `task check:clang-tidy`, `task check:asan-ubsan`, etc.
Install prerequisites described in [the reusable guide](docs/cpp-qt-qml-tools.md).
Checks preserve source files and save logs, native results and JSON summaries in
ignored `reports/`; inspect `reports/latest/summary.md` after any failure.
Missing tools fail explicitly. Checks and builds share a CPU budget based on available CPUs (`CHECK_JOBS` can lower it).
The same guide can be kept at `~/Documents/cpp-qt-qml-tools.md` for other projects;
repository checks do not depend on that external copy.

On Arch Linux, install the optional `arch-audit` package and run `task audit-arch`
to check installed project dependencies against Arch distribution advisories.
Project dependency findings make the task exit nonzero. Other host findings are
informational. `task check:dependencies` is a compatibility alias.

See [pilot validation results](docs/tooling-validation.md) for measured timings,
reviewed exceptions, and historical distribution-advisory findings.
