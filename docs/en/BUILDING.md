# Building DeskPet on Linux

## Requirements

- CMake 3.20 or newer.
- A C++20-compatible compiler (GCC or Clang).
- Ninja.
- Qt 6 Widgets and Network 6.2+.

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

The installer requires `deskpet` and `deskpet-uninstaller` beside it. It supports Spanish and English, detects the system locale by default, and installs per-user (no administrator permissions) to `~/.local/share/DeskPet` by default.

Preflight checks validate the runtime files, destination permissions, and available disk space. A progress dialog reports installation stages. Runtime replacement is staged and the previous executable is retained for rollback if activation fails. Running the installer again over an existing installation serves as repair/reinstall. A GitHub Releases check reports whether a newer version exists; downloading and applying updates is not automated yet.

A separate uninstaller is placed in the installation directory and added to the application menu. It removes the selected installation and desktop shortcuts. Configuration is preserved by default; users can explicitly opt to remove it.

Installer preferences are persisted, but runtime enforcement will be implemented with the corresponding runtime subsystems. The runtime is still a command-line foundation, not the final desktop pet. Windows support will be added later.

The runtime also supports `--help` and `--version`.
