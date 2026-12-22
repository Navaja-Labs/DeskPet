# Arquitectura de DeskPet

## Estado

Este documento describe la arquitectura inicial de la Fase 1. Las capas futuras se incorporarán cuando exista una implementación verificable que las necesite.

## Principios

- **Núcleo independiente:** la lógica central no debe depender de APIs del sistema operativo.
- **Plataformas aisladas:** ventanas, memoria compartida y otras APIs nativas pertenecen a adaptadores específicos.
- **Dependencias explícitas:** cada módulo declara lo que necesita; se evita el acoplamiento global.
- **Propiedad segura:** los recursos deben administrarse mediante RAII.
- **Renderizado predecible:** las futuras rutas de renderizado evitarán trabajo y asignaciones innecesarias por fotograma.

## Capas previstas

| Capa | Responsabilidad |
| --- | --- |
| Core | Ciclo de vida y coordinación de la aplicación. |
| Platform | Integración con Linux y, posteriormente, Windows. |
| Renderer | Renderizado 2D por software (DPR). |
| Assets | Lectura, validación y caché de recursos (DPC). |
| Behavior | Estados, movimiento e interacción de las mascotas. |

Las capas Renderer, Assets y Behavior son objetivos de fases posteriores; no se crean implementaciones ficticias en esta fase.

## Estado actual

- deskpet_core: biblioteca C++ independiente de plataforma.
- deskpet: ejecutable mínimo para comprobar el arranque.
- deskpet_tests: pruebas básicas ejecutadas mediante CTest.

La ventana nativa y el backend gráfico todavía no están implementados.
