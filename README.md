# DeskPet

A lightweight, native desktop companion focused on low resource usage and a clean, modular architecture.

## Project status

**Current phase: Configuration and system-detection foundation.**

The C++20/CMake project now includes a shared core library, a configuration model and INI persistence, best-effort system information detection, a command-line diagnostics mode, and CTest coverage for the core modules.

The settings interface, installer, native desktop window, DPR software renderer, DPC asset cache, animation system, and pet behavior are not implemented yet. The process memory budget is **up to 20 MB as a design target**, not a measured result or guarantee. Actual usage will be measured as components are implemented.

## Build

Requirements: CMake 3.20+, a C++20 compiler, and Ninja (recommended).

\`\`\`bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
\`\`\`

Run the diagnostic report with:

\`\`\`bash
./build/linux-debug/deskpet --diagnostics
\`\`\`

The executable also supports \`--help\` and \`--version\`.

See [build instructions in English](docs/en/BUILDING.md) and [instrucciones en español](docs/es/BUILDING.md).

## Architecture

See [English architecture notes](docs/en/ARCHITECTURE.md) and [arquitectura en español](docs/es/ARCHITECTURE.md).

## Platforms

Linux is the first development target. Windows-specific system detection is being prepared. X11 and Wayland are detected separately; their windowing capabilities will be handled by dedicated backends.

## License

The project license has not been selected yet.
