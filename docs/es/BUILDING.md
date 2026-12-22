# Compilar DeskPet en Linux

## Requisitos

- CMake 3.20 o posterior.
- Compilador compatible con C++20 (GCC o Clang).
- Ninja.
- Qt 6 Widgets y Network 6.2 o posterior.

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

El instalador es independiente y requiere que `deskpet` y `deskpet-uninstaller` estén junto a él. Permite elegir Español o English y detecta el idioma del sistema como selección inicial. La instalación es por usuario, no necesita permisos de administrador y utiliza por defecto `~/.local/share/DeskPet`.

Antes de instalar comprueba archivos, permisos y espacio disponible. Muestra el progreso, prepara copias temporales y conserva el ejecutable anterior para poder restaurarlo si falla la sustitución. Reinstalar sobre una carpeta existente sirve como operación de reparación. También incluye un botón para consultar la última versión publicada en GitHub Releases; por ahora detecta versiones nuevas, pero no descarga ni aplica actualizaciones automáticamente.

Se instala un desinstalador en la carpeta de DeskPet y se crea un acceso en el menú de aplicaciones. El desinstalador elimina la instalación seleccionada y los accesos directos. Conserva la configuración por defecto; el usuario puede desmarcar esa opción para eliminarla también.

Las preferencias del instalador se guardan en `config.ini`; su aplicación efectiva llegará con los módulos correspondientes del runtime. El runtime actual todavía es una base de línea de comandos, no la mascota final. Windows se implementará posteriormente.

También están disponibles `--help` y `--version`.

## Sin presets

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```
