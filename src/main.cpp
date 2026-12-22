#include "deskpet/config/config_manager.hpp"
#include "deskpet/core/application.hpp"
#include "deskpet/system/sys_info.hpp"
#include "deskpet/system/gpu_policy.hpp"
#include "deskpet/system/steam_game_monitor.hpp"

#include <cstdint>
#include <iostream>
#include <string_view>

namespace {

void print_help(const deskpet::core::Application& application) {
    std::cout << application.name() << " " << application.version() << "\n"
              << "Uso: deskpet [opcion]\n\n"
              << "Opciones:\n"
              << "  --help          Muestra esta ayuda.\n"
              << "  --version       Muestra la version.\n"
              << "  --diagnostics   Muestra la deteccion del sistema y la configuracion.\n"
              << "  --steam-status  Comprueba si Steam y un juego de Steam estan activos.\n";
}

void print_diagnostics() {
    const auto system = deskpet::system::SysInfo::detect();
    const deskpet::config::ConfigManager config_manager{
        deskpet::config::ConfigManager::default_file_path()};
    const auto settings = config_manager.load();

    constexpr std::uint64_t bytes_per_mib = 1024U * 1024U;
    std::cout << "=== Diagnostico de DeskPet ===\n"
              << "Sistema operativo: " << deskpet::system::to_string(system.operating_system) << '\n'
              << "Arquitectura: " << system.architecture << '\n'
              << "Entorno de escritorio: " << system.desktop_environment << '\n'
              << "Sesion grafica: " << deskpet::system::to_string(system.session_protocol) << '\n'
              << "Memoria RAM total: ";
    if (system.total_memory_bytes == 0U) {
        std::cout << "No disponible\n";
    } else {
        std::cout << (system.total_memory_bytes / bytes_per_mib) << " MiB\n";
    }

    const auto gpu_policy = deskpet::system::gpu_runtime_policy(system.dedicated_vram_bytes, settings.gpu_mode, settings.renderer == deskpet::config::Renderer::Gpu, system.gpu_detected);
    std::cout << "GPU detectada: " << (system.gpu_detected ? "si" : "no") << '\n'
              << "Adaptadores: " << system.gpu_devices << '\n'
              << "GPU integrada detectada: " << (system.integrated_gpu_detected ? "si" : "no") << '\n'
              << "GPU dedicada detectada: " << (system.dedicated_gpu_detected ? "si" : "no") << '\n'
              << "VRAM dedicada detectada: " << (system.dedicated_vram_bytes / deskpet::system::bytes_per_mib) << " MiB\n"
              << "GPU automatica (> 8 GiB): " << (gpu_policy.automatic_gpu_acceleration ? "si" : "no") << '\n'
              << "GPU activa segun perfil: " << (gpu_policy.use_gpu ? "si" : "no") << '\n'
              << "Presupuesto maximo de VRAM: " << (gpu_policy.memory_budget_bytes / deskpet::system::bytes_per_mib) << " MiB\n"
              << "Archivo de configuracion: " << config_manager.file_path().string() << '\n'
              << "FPS configurados: " << settings.fps << '\n'
              << "Perfil de memoria: " << deskpet::config::to_string(settings.memory_profile) << '\n'
              << "Renderizador preferido: " << deskpet::config::to_string(settings.renderer) << '\n'
              << "Modo GPU: " << deskpet::config::to_string(settings.gpu_mode) << '\n'
              << "Aceleracion GPU permitida: " << (settings.gpu_acceleration ? "si" : "no") << '\n';
}

void print_steam_status() {
    const auto status = deskpet::system::SteamGameMonitor::detect();
    std::cout << "=== Estado de Steam ===\n"
              << "Deteccion disponible: " << (status.detection_supported ? "si" : "no") << '\n'
              << "Cliente Steam: " << (status.client_running ? "abierto" : "cerrado/no detectado") << '\n'
              << "Juego de Steam: " << (status.game_running ? "ejecutandose" : "no detectado") << '\n';
    if (status.game_running) {
        std::cout << "Proceso: " << status.game_process_name << " (PID " << status.game_process_id << ")\n";
    }
}

} // namespace

int main(int argc, char* argv[]) {
    const deskpet::core::Application application{};

    if (argc == 1) {
        std::cout << application.name() << " " << application.version()
                  << " — infraestructura inicial lista. Usa --help para ver opciones.\n";
        return 0;
    }

    const std::string_view argument{argv[1]};
    if (argument == "--help" || argument == "-h") {
        print_help(application);
        return 0;
    }
    if (argument == "--version" || argument == "-v") {
        std::cout << application.name() << " " << application.version() << '\n';
        return 0;
    }
    if (argument == "--steam-status") {
        if (argc != 2) {
            std::cerr << "--steam-status no acepta argumentos adicionales.\n";
            return 2;
        }
        print_steam_status();
        return 0;
    }
    if (argument == "--diagnostics") {
        if (argc != 2) {
            std::cerr << "--diagnostics no acepta argumentos adicionales.\n";
            return 2;
        }
        print_diagnostics();
        return 0;
    }

    std::cerr << "Opcion desconocida: " << argument << "\n";
    print_help(application);
    return 2;
}
