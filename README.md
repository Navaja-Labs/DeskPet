# DeskPet

A lightweight, native desktop companion focused on low resource usage and a clean, modular architecture.

## Project status

**Current phase: native Linux launcher foundation.**

The C++20/CMake project includes a shared core library, configuration persistence, best-effort system detection, command-line diagnostics, CTest coverage, and a Qt 6 installer. The installer supports Spanish and English, per-user installation, configurable preferences, application-menu entries, optional autostart, preflight checks, a progress dialog, staged runtime replacement with rollback, and a GitHub Releases version check.

The build also produces a separate per-user uninstaller. It removes the selected DeskPet installation and desktop shortcuts; configuration is preserved by default and can be explicitly removed. Re-running the installer over an existing installation acts as a repair/reinstall operation.

The installer expects `deskpet`, `deskpet-launcher`, and `deskpet-uninstaller` beside `deskpet-installer`. It installs all three per-user, creates the application-menu shortcut for the native launcher, and removes the launcher and its shortcut during uninstall.

A native Qt 6 launcher (`deskpet-launcher`) is now included for Linux. It provides runtime discovery and process controls, a one-time low-memory shutdown notice, and quick settings for FPS, GPU profile, and Steam-game visibility. It reads and writes the same per-user configuration as the installer. The launcher is a real native desktop application; it does not run inside a browser, emulator, or virtual machine. The pet's graphical runtime is still under development, so the launcher clearly reports that the current `deskpet` executable is only the command-line foundation.
 The runtime is still an early command-line foundation, not yet the desktop pet application. The installed application-menu entry opens `deskpet-launcher`, which controls the runtime executable. Installation does not require administrator permissions or modify system-wide locations. Update checking currently detects newer GitHub Releases; downloading and applying updates is not yet automated.

A cross-platform memory-pressure guard foundation now reads available physical memory (Linux `/proc/meminfo` and Windows memory status), requires three consecutive low-memory samples, and can persist a one-time `low_memory` shutdown reason for the next launch. Its threshold is the greater of 256 MiB or 5% of physical RAM. The guard requests a graceful application shutdown; it never force-kills processes or terminates other applications. The guard can persist a one-time shutdown reason for the native launcher to display on its next start; runtime-loop enforcement remains pending.\n\nThe native pet window, DPR software renderer, DPC asset cache, animation system, and pet behavior are not implemented yet. A Linux Steam monitor now detects the Steam client and games launched with SteamAppId/SteamGameId in their process environment. The default `hide_when_steam_game_running=true` preference and a UI-independent visibility controller implement the intended policy: hide while a Steam game runs, allow a temporary show/hide toggle with Ctrl+Shift+grave, and restore normal visibility after the game exits. The CLI can inspect detection with `deskpet --steam-status`. The global shortcut is defined as the runtime contract but cannot yet be registered with the desktop session until the native GUI/window backend is implemented; therefore this commit adds the detection and visibility logic, not a visible pet overlay. Installer preferences are persisted, while runtime enforcement will be implemented with those subsystems. The process memory budget is **up to 20 MB as a design target**, not a measured result or guarantee.

### GPU and memory efficiency

DeskPet's GPU policy offers Automatic, Efficient, Balanced, Performance, and Disabled profiles. Automatic acceleration is enabled only when the largest detected dedicated GPU adapter has strictly more than 8 GiB of VRAM; at 8 GiB or below it stays off. Explicit profiles are user overrides, but they still require a detected adapter and the GPU renderer to be selected. Every profile carries a hard GPU-memory budget of **30 MiB maximum**; this is a ceiling, not a target or a reservation. The current system detector distinguishes integrated/shared-memory and dedicated adapters where platform metadata allows it. It reads dedicated VRAM from AMD DRM sysfs entries, NVIDIA procfs metadata, and Windows DXGI adapters. When multiple Windows adapters exist, it uses the largest dedicated-memory adapter rather than adding adapter capacities together; Linux currently reports the integrated classification as a best-effort fallback when no dedicated heap is exposed. If VRAM cannot be identified, automatic acceleration stays off. The graphics renderer is not implemented yet, so this policy is currently detection/configuration groundwork; actual allocation enforcement and runtime measurements must be added with the renderer. The 20 MB target refers to **system RAM used by the DeskPet process**, not VRAM. System RAM cannot simply be transferred into dedicated GPU memory. Integrated GPUs may dynamically share system RAM, while dedicated GPUs use their own VRAM; forcing extra shared-memory use would not inherently improve smoothness and could reduce memory available to the system. DeskPet will prioritize low-overhead rendering: a configurable frame-rate cap, low-detail animation mode, no idle/background redraws, pausing when hidden or locked, compact texture assets, and cached/reused render resources. GPU acceleration will be optional and should use an efficiency-oriented profile by default rather than continuously rendering at maximum speed. These are design goals; actual GPU/RAM use must be measured once the graphical runtime exists.

## Build

Requirements: CMake 3.20+, a C++20 compiler, Ninja (recommended), and Qt 6 Widgets and Network (6.2+).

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

The installer, runtime, and uninstaller executables are built into the same directory. The runtime also supports `--help` and `--version`.

See [English build instructions](docs/en/BUILDING.md) and [instrucciones en español](docs/es/BUILDING.md).

## Architecture

See [English architecture notes](docs/en/ARCHITECTURE.md) and [arquitectura en español](docs/es/ARCHITECTURE.md).

## Platforms

Linux is the first installer target. Windows installer support will be added later. X11 and Wayland are detected separately; native windowing capabilities will be handled by dedicated backends.

## License

The project license has not been selected yet.

## Native desktop runtime (Phase 1)

The Linux-first native runtime is now being introduced as the `deskpet` executable. It uses Qt 6 Widgets to create a transparent, frameless desktop surface, runs its paint loop at the FPS configured in the shared DeskPet settings, and monitors system memory through the existing Memory Guard. A lightweight vector test companion is included to validate the window and rendering loop; it is not the final fox artwork or animation system.

The previous diagnostic command-line application remains available as `deskpet-cli` (`--diagnostics`, `--steam-status`, `--version`). The launcher continues to start `deskpet`, which now opens the native runtime.

Build on Linux with Qt 6 Widgets installed:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
./build/debug/deskpet
```

This first runtime milestone uses Qt's software painting path. GPU rendering, asset loading, production pet animation, movement, and multi-pet interactions are later milestones. The configured 30 MiB GPU ceiling is not treated as an allocation target; this initial renderer does not allocate GPU textures.
