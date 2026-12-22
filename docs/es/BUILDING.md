# Compilar DeskPet en Linux

## Requisitos

- CMake 3.20 o posterior.
- Compilador compatible con C++20 (GCC o Clang).
- Ninja (recomendado).

En CachyOS/Arch, las herramientas habituales están disponibles en los repositorios oficiales.

## Compilación Debug

Desde la raíz del repositorio:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

## Compilación Release

```bash
cmake --preset linux-release
cmake --build --preset linux-release
```

## Sin presets

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

No se necesitan bibliotecas gráficas externas para compilar esta infraestructura inicial.
