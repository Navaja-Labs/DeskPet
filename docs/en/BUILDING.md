# Building DeskPet on Linux

## Requirements

- CMake 3.20 or newer.
- A C++20-compatible compiler (GCC or Clang).
- Ninja.
- Qt 6 Widgets 6.2+ for the installer.

On CachyOS/Arch:

```bash
sudo pacman -S --needed git cmake ninja base-devel qt6-base
```

## Debug build

From the repository root:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

## Executables

System diagnostics:

```bash
./build/debug/deskpet --diagnostics
```

Launch the installer:

```bash
./build/debug/deskpet-installer
```

The installer is a separate executable and must be next to the `deskpet` runtime. Its first screen lets users choose Spanish or English and defaults to the detected system locale. The current installation is per-user under `~/.local/share/DeskPet`, creates an application-menu entry, and optionally enables autostart.

**Status:** the installer currently copies the existing runtime executable. The runtime is still a command-line foundation, not the final desktop pet. Windows support and a dedicated uninstaller will be developed in later stages.

The runtime also supports `--help` and `--version`.
