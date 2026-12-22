# DeskPet Architecture

## Status

This document describes the initial Phase 1 architecture. Future layers will be added when there is a verified implementation that needs them.

## Principles

- **Platform-independent core:** core logic must not depend on operating-system APIs.
- **Isolated platform backends:** windows, shared memory, and other native APIs belong in platform-specific adapters.
- **Explicit dependencies:** each module declares what it needs; avoid global coupling.
- **Safe ownership:** resources should be managed through RAII.
- **Predictable rendering:** future rendering paths should avoid unnecessary per-frame work and allocations.

## Planned layers

| Layer | Responsibility |
| --- | --- |
| Core | Application lifecycle and coordination. |
| Platform | Linux integration and, later, Windows support. |
| Renderer | 2D software rendering (DPR). |
| Assets | Asset loading, validation, and caching (DPC). |
| Behavior | Pet states, movement, and interaction. |

Renderer, Assets, and Behavior are later-phase goals; this phase does not create fake implementations.

## Current status

- deskpet_core: platform-independent C++ library.
- deskpet: minimal startup executable.
- deskpet_tests: basic tests executed through CTest.

The native window and graphics backend are not implemented yet.
