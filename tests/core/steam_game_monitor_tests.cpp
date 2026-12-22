#include "deskpet/system/steam_game_monitor.hpp"
#include "deskpet/runtime/presence_controller.hpp"

#include <iostream>
#include <string>
#include <string_view>

namespace {
[[nodiscard]] bool check(bool condition, std::string_view message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
}

int main() {
    using deskpet::system::SteamGameMonitor;
    using deskpet::runtime::PresenceController;

    bool passed = true;
    const std::string valid_app{"SteamAppId=570\0PATH=/usr/bin\0", 29};
    const std::string valid_game{"SteamGameId=123456\0", 19};
    const std::string zero_id{"SteamAppId=0\0", 13};
    const std::string unrelated{"PATH=/usr/bin\0HOME=/home/user\0", 30};

    passed &= check(SteamGameMonitor::has_game_id_environment(valid_app), "detect SteamAppId");
    passed &= check(SteamGameMonitor::has_game_id_environment(valid_game), "detect SteamGameId");
    passed &= check(!SteamGameMonitor::has_game_id_environment(zero_id), "ignore zero Steam app id");
    passed &= check(!SteamGameMonitor::has_game_id_environment(unrelated), "ignore unrelated process environment");

    PresenceController presence;
    passed &= check(presence.is_visible(), "pet visible when no game is running");
    presence.set_steam_game_running(true);
    passed &= check(!presence.is_visible(), "hide pet when a Steam game starts");
    presence.toggle_hotkey();
    passed &= check(presence.is_visible(), "hotkey temporarily shows pet during a game");
    presence.toggle_hotkey();
    passed &= check(!presence.is_visible(), "second hotkey press hides pet during a game");
    presence.set_steam_game_running(false);
    passed &= check(presence.is_visible(), "restore normal visibility when game exits");

    return passed ? 0 : 1;
}
