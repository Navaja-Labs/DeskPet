#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace deskpet::system {

struct SteamStatus final {
    bool detection_supported{false};
    bool client_running{false};
    bool game_running{false};
    std::uint64_t game_process_id{0};
    std::string game_process_name;
};

class SteamGameMonitor final {
public:
    [[nodiscard]] static SteamStatus detect();

    // Steam exports these variables to games launched by its client.
    // Exposed separately so parsing can be tested without a running game.
    [[nodiscard]] static bool has_game_id_environment(std::string_view environment);
};

} // namespace deskpet::system
