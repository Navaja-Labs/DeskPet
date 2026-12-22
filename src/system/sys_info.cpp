#include "deskpet/system/sys_info.hpp"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <cstdint>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#include <dxgi.h>
#elif defined(__linux__)
#include <fstream>
#endif

namespace deskpet::system {
namespace {

[[nodiscard]] std::string env(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
}

[[nodiscard]] std::string architecture_name() {
#if defined(__x86_64__) || defined(_M_X64)
    return "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
    return "aarch64";
#elif defined(__i386__) || defined(_M_IX86)
    return "x86";
#else
    return "unknown";
#endif
}

#if defined(__linux__)
[[nodiscard]] std::uint64_t read_total_memory() {
    std::ifstream input{"/proc/meminfo"};
    std::string key;
    std::uint64_t value = 0;
    std::string unit;
    while (input >> key >> value >> unit) {
        if (key == "MemTotal:") {
            return value * 1024U;
        }
        std::string remainder;
        std::getline(input, remainder);
    }
    return 0;
}

[[nodiscard]] std::uint64_t read_dedicated_vram() {
    const std::filesystem::path drm_path{"/sys/class/drm"};
    std::error_code ec;
    if (!std::filesystem::is_directory(drm_path, ec)) return 0;

    std::uint64_t largest_heap = 0;
    for (std::filesystem::directory_iterator it{drm_path, ec}, end; !ec && it != end; it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (name.size() <= 4 || name.rfind("card", 0) != 0) continue;
        const std::string suffix = name.substr(4);
        if (suffix.find_first_not_of("0123456789") != std::string::npos) continue;

        // Linux DRM exposes this value on drivers with dedicated VRAM (for example amdgpu).
        std::ifstream memory_file{it->path() / "device" / "mem_info_vram_total"};
        std::uint64_t bytes = 0;
        if (memory_file >> bytes) largest_heap = (bytes > largest_heap) ? bytes : largest_heap;
    }
    const std::filesystem::path nvidia_path{"/proc/driver/nvidia/gpus"};
    ec.clear();
    if (std::filesystem::is_directory(nvidia_path, ec)) {
        for (std::filesystem::directory_iterator it{nvidia_path, ec}, end; !ec && it != end; it.increment(ec)) {
            std::ifstream information{it->path() / "information"};
            std::string line;
            while (std::getline(information, line)) {
                constexpr const char* prefix = "Video Memory:";
                if (line.rfind(prefix, 0) != 0) continue;
                const auto digit = line.find_first_of("0123456789");
                if (digit == std::string::npos) continue;
                try {
                    const auto mib = std::stoull(line.substr(digit));
                    const std::uint64_t bytes = mib * 1024ULL * 1024ULL;
                    if (bytes > largest_heap) largest_heap = bytes;
                } catch (...) {
                    // Ignore invalid driver metadata.
                }
            }
        }
    }
    return largest_heap;
}

[[nodiscard]] std::string detect_drm_devices(bool& detected) {
    const std::filesystem::path drm_path{"/sys/class/drm"};
    std::error_code ec;
    if (!std::filesystem::is_directory(drm_path, ec)) return "No se detectó información de GPU";

    std::string devices;
    for (std::filesystem::directory_iterator it{drm_path, ec}, end; !ec && it != end; it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (name.size() <= 4 || name.rfind("card", 0) != 0) continue;
        const std::string suffix = name.substr(4);
        if (suffix.find_first_not_of("0123456789") != std::string::npos) continue;
        detected = true;
        if (!devices.empty()) devices += ", ";
        devices += name;
    }
    return devices.empty() ? "GPU no identificada" : devices;
}
#endif

} // namespace

SystemInfo SysInfo::detect() {
    SystemInfo info{};
    info.architecture = architecture_name();

#if defined(_WIN32)
    info.operating_system = OperatingSystem::Windows;
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory) != 0) info.total_memory_bytes = memory.ullTotalPhys;

    IDXGIFactory1* factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory)))) {
        for (UINT index = 0; ; ++index) {
            IDXGIAdapter1* adapter = nullptr;
            const HRESULT result = factory->EnumAdapters1(index, &adapter);
            if (result == DXGI_ERROR_NOT_FOUND || FAILED(result) || adapter == nullptr) break;

            DXGI_ADAPTER_DESC1 description{};
            if (SUCCEEDED(adapter->GetDesc1(&description)) &&
                (description.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0U) {
                info.gpu_detected = true;
                const auto adapter_vram = static_cast<std::uint64_t>(description.DedicatedVideoMemory);
                if (adapter_vram > info.dedicated_vram_bytes) info.dedicated_vram_bytes = adapter_vram;
                if (adapter_vram > 0U) info.dedicated_gpu_detected = true;
                else if (description.SharedSystemMemory > 0U) info.integrated_gpu_detected = true;
                info.gpu_devices = "Adaptador gráfico detectado";
            }
            adapter->Release();
        }
        factory->Release();
    }
#elif defined(__linux__)
    info.operating_system = OperatingSystem::Linux;
    info.total_memory_bytes = read_total_memory();
    info.desktop_environment = env("XDG_CURRENT_DESKTOP");
    if (info.desktop_environment.empty()) info.desktop_environment = env("XDG_SESSION_DESKTOP");
    if (info.desktop_environment.empty()) info.desktop_environment = "unknown";

    if (!env("WAYLAND_DISPLAY").empty()) info.session_protocol = SessionProtocol::Wayland;
    else if (!env("DISPLAY").empty()) info.session_protocol = SessionProtocol::X11;

    info.gpu_devices = detect_drm_devices(info.gpu_detected);
    info.dedicated_vram_bytes = read_dedicated_vram();
    info.dedicated_gpu_detected = info.dedicated_vram_bytes > 0U;
    info.integrated_gpu_detected = info.gpu_detected && !info.dedicated_gpu_detected;
#else
    info.operating_system = OperatingSystem::Unknown;
#endif
    return info;
}

std::string to_string(OperatingSystem value) {
    switch (value) {
    case OperatingSystem::Linux: return "Linux";
    case OperatingSystem::Windows: return "Windows";
    case OperatingSystem::Unknown: return "Desconocido";
    }
    return "Desconocido";
}

std::string to_string(SessionProtocol value) {
    switch (value) {
    case SessionProtocol::Wayland: return "Wayland";
    case SessionProtocol::X11: return "X11";
    case SessionProtocol::Unknown: return "Desconocido";
    }
    return "Desconocido";
}

} // namespace deskpet::system
