#pragma once

#include <string_view>

namespace deskpet::runtime {

inline constexpr std::string_view pet_toggle_shortcut = "Ctrl+Shift+`";

// UI-independent visibility policy. The desktop backend will bind the global
// Ctrl+Shift+grave shortcut to toggle_hotkey().
class PresenceController final {
public:
    void set_steam_game_running(bool running) noexcept {
        if (running != steam_game_running_) {
            steam_game_running_ = running;
            game_override_visible_ = false;
        }
    }

    void toggle_hotkey() noexcept {
        if (steam_game_running_) game_override_visible_ = !game_override_visible_;
        else visible_without_game_ = !visible_without_game_;
    }

    [[nodiscard]] bool is_visible() const noexcept {
        return steam_game_running_ ? game_override_visible_ : visible_without_game_;
    }

    [[nodiscard]] bool steam_game_running() const noexcept { return steam_game_running_; }

private:
    bool steam_game_running_{false};
    bool game_override_visible_{false};
    bool visible_without_game_{true};
};

} // namespace deskpet::runtime
