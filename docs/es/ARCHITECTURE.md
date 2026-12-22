# Arquitectura de DeskPet

## Estado

La infraestructura inicial está implementada. La prioridad actual es preparar la configuración y la detección del sistema antes de desarrollar la interfaz gráfica, el instalador o la mascota.

## Principios

- **Núcleo ligero:** el proceso residente no debe cargar componentes de configuración visual ni del instalador.
- **Plataformas aisladas:** las APIs específicas de Linux y Windows se mantienen detrás de módulos dedicados.
- **Dependencias explícitas:** cada módulo declara lo que necesita; se evita el acoplamiento global.
- **Propiedad segura:** los recursos deben administrarse mediante RAII.
- **Fallos tolerantes:** la información del sistema es de mejor esfuerzo y debe disponer de valores de respaldo.

## Arquitectura prevista

| Componente | Responsabilidad |
| --- | --- |
| `deskpet` | Proceso principal residente. |
| `deskpet-launcher` | Launcher nativo Qt 6 para iniciar/detener el runtime y editar ajustes básicos. |
| `deskpet-installer` | Instalación, actualización y desinstalación (fase futura). |
| `deskpet_core` | Biblioteca compartida con lógica común. |
| Config | Preferencias, valores predeterminados y persistencia INI. |
| System | Detección de sistema operativo, sesión, arquitectura, RAM y GPU. |
| Renderer | Renderizado 2D por software (DPR), fase futura. |
| Assets | Lectura, validación y caché de recursos (DPC), fase futura. |
| Behavior | Estados, movimiento e interacción de mascotas, fase futura. |

## Configuración actual

Los valores iniciales incluyen inicio automático habilitado como preferencia, aceleración GPU deshabilitada, renderizado por software, 24 FPS, perfil de memoria bajo, calidad normal, aparición aleatoria habilitada y notificaciones deshabilitadas.

El idioma se detecta desde el entorno del sistema; si no se reconoce español o inglés, se utiliza español. La activación real del inicio automático corresponderá al instalador y requerirá consentimiento explícito.

La configuración se almacena en `$XDG_CONFIG_HOME/deskpet/config.ini` o, si no existe una ruta XDG válida, en `~/.config/deskpet/config.ini`. En Windows se utiliza AppData.

## Presupuesto de memoria

El objetivo de diseño para el proceso principal es mantenerse en un máximo orientativo de **20 MB de RAM**. No es una medición actual ni una garantía: se validará con compilaciones optimizadas y mediciones reales a medida que se incorporen la ventana, el renderizador y los recursos. La estabilidad y la calidad de la arquitectura tienen prioridad sobre microoptimizaciones que compliquen el código.

## Detección del sistema

La detección Linux consulta variables de entorno, `/proc/meminfo` y entradas DRM de `/sys/class/drm`. En Windows se consultan APIs nativas para memoria y adaptadores DXGI. Detectar una GPU no significa que exista un backend de renderizado acelerado compatible.

## Pruebas

Las pruebas de configuración y detección se ejecutan mediante CTest. La detección del hardware es informativa y no altera el sistema.

El launcher nativo Qt 6 ya está implementado con controles básicos y aviso de cierre por memoria baja. La ventana de la mascota y los backends gráficos todavía no están implementados.
