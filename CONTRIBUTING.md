# Contributing to DeskPet

Thank you for your interest in DeskPet.

## Development workflow

1. Keep changes focused and small.
2. Preserve the separation between core code and platform-specific code.
3. Use C++20 and follow the existing naming and formatting conventions.
4. Prefer RAII and value semantics; document ownership when it is not obvious.
5. Add or update tests for behavior changes.
6. Update both Spanish and English documentation when user-facing project guidance changes.
7. Build and run tests before submitting changes.

## Local verification

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

## Scope

Do not add platform APIs, rendering systems, asset formats, or runtime dependencies without a clear design and review.
