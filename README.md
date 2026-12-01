# Strata Desktop Companion Application

**Strata** is the modern Wayland-native desktop companion application and live layer visualizer for ergonomic mechanical keyboards (ZMK Eyelash Corne, QMK ZSA Voyager).

Built with **C++23**, **Qt 6**, and **QML**, communicating over the user session bus with the [`stratad`](https://github.com/lebedenko/strata) daemon.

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
- Arch Linux / Linux with Wayland
- C++23 compliant compiler (GCC 14+ / Clang 18+)
- CMake 3.25+, Ninja
- Qt 6 (Core, Gui, Quick, Qml, Widgets, DBus, Svg)
- `tomlplusplus`
- `task` (Taskfile runner)

### Tasks
```bash
# 1. Build release binaries
task build

# 2. Run unit test suite
task test

# 3. Install binary and desktop launcher
task install

# 4. Launch visualizer
strata

# Or start directly to tray
strata --minimized
```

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
