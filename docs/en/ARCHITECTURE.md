# DeskPet Architecture

## Status

The initial infrastructure is in place. The current priority is configuration and system detection before implementing the settings UI, installer, or pet.

## Principles

- **Lightweight core:** the resident process must not load settings UI or installer components.
- **Isolated platforms:** Linux- and Windows-specific APIs stay behind dedicated modules.
- **Explicit dependencies:** each module declares its requirements; avoid global coupling.
- **Safe ownership:** resources should be managed through RAII.
- **Fault tolerance:** system information is best-effort and must provide safe fallbacks.

## Planned architecture

| Component | Responsibility |
| --- | --- |
| `deskpet` | Main resident process. |
| `deskpet-settings` | Independent preferences UI (future phase). |
| `deskpet-installer` | Installation, updates, and uninstallation (future phase). |
| `deskpet_core` | Shared library containing common logic. |
| Config | Preferences, defaults, and INI persistence. |
| System | OS, session, architecture, RAM, and GPU detection. |
| Renderer | 2D software rendering (DPR), future phase. |
| Assets | Asset loading, validation, and caching (DPC), future phase. |
| Behavior | Pet states, movement, and interaction, future phase. |

## Current configuration

Defaults include autostart enabled as a preference, GPU acceleration disabled, software rendering, 24 FPS, low memory profile, normal quality, random appearance enabled, and notifications disabled.

The system language is detected when possible. Unsupported or unavailable locales fall back to Spanish. Actual autostart activation belongs to the installer and requires explicit user consent.

Configuration is stored in `$XDG_CONFIG_HOME/deskpet/config.ini`, or `~/.config/deskpet/config.ini` when no valid XDG path is set. Windows uses AppData.

## Memory budget

The main process has a design target of **up to 20 MB of RAM**. This is not a current measurement or guarantee; it will be validated with optimized builds and real measurements as the window, renderer, and assets are added. Stability and sound architecture take priority over micro-optimizations that make the code unnecessarily complex.

## System detection

Linux detection reads environment variables, `/proc/meminfo`, and DRM entries under `/sys/class/drm`. Windows uses native APIs for memory and DXGI adapters. Detecting a GPU does not imply that an accelerated rendering backend is available.

## Tests

Configuration and system detection tests run through CTest. Hardware detection is informational and does not modify the system.

The native window, settings UI, installer, and graphics backends are not implemented yet.
