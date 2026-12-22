# DeskPet

A lightweight, native desktop companion focused on low resource usage and a clean, modular architecture.

## Project status

**Current phase: Phase 1 — Infrastructure (in progress).**

The repository contains the initial C++20/CMake foundation, a platform-independent core, a minimal executable, basic CTest coverage, and bilingual developer documentation.

The native desktop window, DPR software renderer, DPC asset cache, animation system, and pet behavior are not implemented yet.

## Build

Requirements: CMake 3.20+, a C++20 compiler, and Ninja (recommended).

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

See [build instructions in English](docs/en/BUILDING.md) and [instrucciones en español](docs/es/BUILDING.md).

## Architecture

See [English architecture notes](docs/en/ARCHITECTURE.md) and [arquitectura en español](docs/es/ARCHITECTURE.md).

## Platforms

Linux is the first development target. Windows support is planned. X11 and Wayland will be treated as distinct Linux backends where their capabilities differ.

## License

The project license has not been selected yet.
