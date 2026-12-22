# DeskPet

A lightweight, native desktop companion focused on low resource usage and a clean, modular architecture.

## Project status

**Current phase: Installer foundation.**

The C++20/CMake project includes a shared core library, configuration persistence, best-effort system detection, command-line diagnostics, and CTest coverage. A separate Qt 6 installer wizard is now being developed for Linux. Its first screen selects Spanish or English (detected from the system locale by default); it supports per-user installation, a destination directory, an application-menu entry, and optional autostart.

The installer currently expects the `deskpet` runtime executable beside `deskpet-installer`. The runtime is still an early command-line foundation, not yet the desktop pet application. The installer does not require administrator permissions and does not modify system-wide locations.

The native desktop window, DPR software renderer, DPC asset cache, animation system, and pet behavior are not implemented yet. The installer now exposes behavior, desktop integration, and performance preferences and persists them in the shared configuration file; runtime enforcement will be implemented with those subsystems. The process memory budget is **up to 20 MB as a design target**, not a measured result or guarantee.

## Build

Requirements: CMake 3.20+, a C++20 compiler, Ninja (recommended), and Qt 6 Widgets (6.2+).

On CachyOS/Arch:

```bash
sudo pacman -S --needed git cmake ninja base-devel qt6-base
```

Build and test:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

Run diagnostics:

```bash
./build/debug/deskpet --diagnostics
```

Launch the installer from the build directory:

```bash
./build/debug/deskpet-installer
```

The installer and runtime must be in the same directory. The executable also supports `--help` and `--version`.

See [English build instructions](docs/en/BUILDING.md) and [instrucciones en español](docs/es/BUILDING.md).

## Architecture

See [English architecture notes](docs/en/ARCHITECTURE.md) and [arquitectura en español](docs/es/ARCHITECTURE.md).

## Platforms

Linux is the first installer target. Windows installer support will be added later. X11 and Wayland are detected separately; native windowing capabilities will be handled by dedicated backends.

## License

The project license has not been selected yet.
