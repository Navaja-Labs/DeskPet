# Building DeskPet on Linux

## Requirements

- CMake 3.20 or newer.
- A C++20-compatible compiler (GCC or Clang).
- Ninja (recommended).

On CachyOS/Arch, the required tools are available in the official repositories.

## Debug build

From the repository root:

\`\`\`bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
\`\`\`

## Release build

\`\`\`bash
cmake --preset linux-release
cmake --build --preset linux-release
\`\`\`

## System diagnostics

After building, inspect detected hardware and the active configuration:

\`\`\`bash
./build/linux-debug/deskpet --diagnostics
\`\`\`

The executable also supports \`--help\` and \`--version\`.

## Without presets

\`\`\`bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
\`\`\`

No external graphics libraries are required to build this initial infrastructure.
