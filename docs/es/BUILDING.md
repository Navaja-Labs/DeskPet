# Compilar DeskPet en Linux

## Requisitos

- CMake 3.20 o posterior.
- Compilador compatible con C++20 (GCC o Clang).
- Ninja.
- Qt 6 Widgets 6.2 o posterior para el instalador.

En CachyOS/Arch:

```bash
sudo pacman -S --needed git cmake ninja base-devel qt6-base
```

## Compilación Debug

Desde la raíz del repositorio:

```bash
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

## Ejecutables

Diagnóstico del sistema:

```bash
./build/debug/deskpet --diagnostics
```

Abrir el instalador:

```bash
./build/debug/deskpet-installer
```

El instalador es independiente y debe estar en el mismo directorio que el ejecutable `deskpet`. Su primera pantalla permite elegir Español o English; detecta el idioma del sistema como selección inicial. La instalación actual es por usuario, dentro de `~/.local/share/DeskPet`, crea una entrada del menú de aplicaciones y permite activar el inicio automático y configurar comportamiento (frecuencia, movimiento, duración visible, descanso, interacción y varias mascotas), escritorio (borde de aparición, monitores, superposición y pantalla completa) y rendimiento (FPS, memoria, CPU, animaciones en segundo plano y ahorro de energía). Las preferencias se guardan en `config.ini`; su aplicación efectiva llegará con los módulos correspondientes del runtime.

**Estado:** el instalador copia el ejecutable de runtime existente. El runtime actual todavía es una base de línea de comandos, no la mascota de escritorio final. Windows y el desinstalador dedicado se implementarán en etapas posteriores.

También están disponibles `--help` y `--version`.

## Sin presets

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```
