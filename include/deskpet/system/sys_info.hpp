#pragma once

#include <cstdint>
#include <string>

namespace deskpet::system {

enum class OperatingSystem { Linux, Windows, Unknown };
enum class SessionProtocol { Wayland, X11, Unknown };

struct SystemInfo final {
    OperatingSystem operating_system{OperatingSystem::Unknown};
    SessionProtocol session_protocol{SessionProtocol::Unknown};
    std::string architecture{"unknown"};
    std::string desktop_environment{"unknown"};
    std::uint64_t total_memory_bytes{0};
    std::uint64_t dedicated_vram_bytes{0};
    bool gpu_detected{false};
    bool integrated_gpu_detected{false};
    bool dedicated_gpu_detected{false};
    std::string gpu_devices{"No se detectó información de GPU"};
};

class SysInfo final {
public:
    [[nodiscard]] static SystemInfo detect();
};

[[nodiscard]] std::string to_string(OperatingSystem value);
[[nodiscard]] std::string to_string(SessionProtocol value);

} // namespace deskpet::system
