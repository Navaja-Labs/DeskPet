#include "deskpet/config/config_manager.hpp"

#include <filesystem>
#include <iostream>\n#include <fstream>
#include <string>

namespace {
[[nodiscard]] bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << '\n';
    return condition;
}
}

int main() {
    const auto directory = std::filesystem::temp_directory_path() / "deskpet-config-tests";
    std::error_code ec;
    std::filesystem::remove_all(directory, ec);
    const deskpet::config::ConfigManager manager{directory / "config.ini"};

    const auto defaults = manager.load();
    bool passed = true;
    passed &= check(defaults.autostart, "autostart defaults to enabled");
    passed &= check(!defaults.gpu_acceleration, "GPU acceleration defaults to disabled");
    passed &= check(defaults.renderer == deskpet::config::Renderer::Software, "software renderer default");
    passed &= check(defaults.fps == 24, "FPS default");
    passed &= check(defaults.memory_profile == deskpet::config::MemoryProfile::Low, "low memory default");
    passed &= check(defaults.animation_quality == deskpet::config::AnimationQuality::Normal, "normal quality default");
    passed &= check(defaults.random_appearance, "random appearance default");
    passed &= check(!defaults.notifications, "notifications default to disabled");

    auto custom = defaults;
    custom.fps = 60;
    custom.notifications = true;
    custom.language = deskpet::config::Language::English;
    std::string error;
    passed &= check(manager.save(custom, &error), "save configuration");
    const auto loaded = manager.load();
    passed &= check(loaded.fps == 60, "FPS round trip");
    passed &= check(loaded.notifications, "boolean round trip");
    passed &= check(loaded.language == deskpet::config::Language::English, "language round trip");

    {
        std::ofstream malformed{directory / "config.ini", std::ios::trunc};
        malformed << "fps=999\\n";
    }
    const auto sanitized = manager.load();
    passed &= check(sanitized.fps == 24, "unsupported FPS falls back to 24");

    std::filesystem::remove_all(directory, ec);
    return passed ? 0 : 1;
}
