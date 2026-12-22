#include "deskpet/config/config_manager.hpp"

#include <array>
#include <cstdlib>
#include <fstream>
#include <string>
#include <system_error>
#include <utility>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#endif

namespace deskpet::config {
namespace {

[[nodiscard]] std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

[[nodiscard]] bool parse_bool(const std::string& value, bool fallback) {
    if (value == "true" || value == "1" || value == "yes") return true;
    if (value == "false" || value == "0" || value == "no") return false;
    return fallback;
}

[[nodiscard]] int parse_fps(const std::string& value) {
    constexpr std::array<int, 7> allowed{12, 18, 24, 30, 45, 60, 75};
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(value, &consumed);
        if (consumed != value.size()) return 24;
        for (const int fps : allowed) {
            if (parsed == fps) return fps;
        }
    } catch (...) {
    }
    return 24;
}

[[nodiscard]] GpuMode parse_gpu_mode(const std::string& value) {
    if (value == "efficient") return GpuMode::Efficient;
    if (value == "balanced") return GpuMode::Balanced;
    if (value == "performance") return GpuMode::Performance;
    if (value == "disabled") return GpuMode::Disabled;
    return GpuMode::Automatic;
}

[[nodiscard]] MemoryProfile parse_memory(const std::string& value) {
    if (value == "balanced") return MemoryProfile::Balanced;
    if (value == "high") return MemoryProfile::High;
    return MemoryProfile::Low;
}

[[nodiscard]] AnimationQuality parse_quality(const std::string& value) {
    if (value == "low") return AnimationQuality::Low;
    if (value == "high") return AnimationQuality::High;
    return AnimationQuality::Normal;
}

[[nodiscard]] Language parse_language(const std::string& value) { return value == "en" ? Language::English : Language::Spanish; }
[[nodiscard]] AppearanceFrequency parse_frequency(const std::string& v) { if(v=="rare") return AppearanceFrequency::Rare; if(v=="frequent") return AppearanceFrequency::Frequent; return AppearanceFrequency::Normal; }
[[nodiscard]] MovementStyle parse_movement(const std::string& v) { if(v=="calm") return MovementStyle::Calm; if(v=="active") return MovementStyle::Active; return MovementStyle::Normal; }
[[nodiscard]] IdleBehavior parse_idle(const std::string& v) { if(v=="explore") return IdleBehavior::Explore; if(v=="sleep") return IdleBehavior::Sleep; return IdleBehavior::Rest; }
[[nodiscard]] ScreenEdge parse_edge(const std::string& v) { if(v=="left") return ScreenEdge::Left; if(v=="right") return ScreenEdge::Right; if(v=="top") return ScreenEdge::Top; if(v=="bottom") return ScreenEdge::Bottom; return ScreenEdge::Any; }
[[nodiscard]] CpuProfile parse_cpu(const std::string& v) { return v=="normal" ? CpuProfile::Normal : CpuProfile::Reduced; }
[[nodiscard]] int parse_duration(const std::string& value) {
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(value, &consumed);
        if (consumed != value.size()) return 10;
        return (parsed == 5 || parsed == 10 || parsed == 20 || parsed == 30) ? parsed : 10;
    } catch (...) {
        return 10;
    }
}

[[nodiscard]] std::string environment_value(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
}

} // namespace

ConfigManager::ConfigManager(std::filesystem::path file_path)
    : file_path_(std::move(file_path)) {}

const std::filesystem::path& ConfigManager::file_path() const noexcept {
    return file_path_;
}

Settings ConfigManager::load() const {
    Settings settings = Settings::defaults();
    settings.language = detect_language();

    std::ifstream input(file_path_);
    if (!input) return settings;

    bool gpu_mode_found = false;
    std::string line;
    while (std::getline(input, line)) {
        line = trim(std::move(line));
        if (line.empty() || line.front() == '#' || line.front() == ';') continue;

        const auto separator = line.find('=');
        if (separator == std::string::npos) continue;

        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));

        if (key == "autostart") settings.autostart = parse_bool(value, settings.autostart);
        else if (key == "gpu_acceleration") settings.gpu_acceleration = parse_bool(value, settings.gpu_acceleration);
        else if (key == "gpu_mode") { settings.gpu_mode = parse_gpu_mode(value); gpu_mode_found = true; }
        else if (key == "renderer") settings.renderer = value == "gpu" ? Renderer::Gpu : Renderer::Software;
        else if (key == "fps") settings.fps = parse_fps(value);
        else if (key == "memory_profile") settings.memory_profile = parse_memory(value);
        else if (key == "animation_quality") settings.animation_quality = parse_quality(value);
        else if (key == "random_appearance") settings.random_appearance = parse_bool(value, settings.random_appearance);
        else if (key == "notifications") settings.notifications = parse_bool(value, settings.notifications);
        else if (key == "language") settings.language = parse_language(value);
        else if (key == "appearance_frequency") settings.appearance_frequency = parse_frequency(value);
        else if (key == "movement_style") settings.movement_style = parse_movement(value);
        else if (key == "visible_duration_seconds") settings.visible_duration_seconds = parse_duration(value);
        else if (key == "idle_behavior") settings.idle_behavior = parse_idle(value);
        else if (key == "cursor_interaction") settings.cursor_interaction = parse_bool(value, settings.cursor_interaction);
        else if (key == "multiple_pets") settings.multiple_pets = parse_bool(value, settings.multiple_pets);
        else if (key == "screen_edge") settings.screen_edge = parse_edge(value);
        else if (key == "multi_monitor") settings.multi_monitor = parse_bool(value, settings.multi_monitor);
        else if (key == "always_on_top") settings.always_on_top = parse_bool(value, settings.always_on_top);
        else if (key == "hide_fullscreen") settings.hide_fullscreen = parse_bool(value, settings.hide_fullscreen);
        else if (key == "pause_when_locked") settings.pause_when_locked = parse_bool(value, settings.pause_when_locked);
        else if (key == "hide_when_steam_game_running") settings.hide_when_steam_game_running = parse_bool(value, settings.hide_when_steam_game_running);
        else if (key == "cpu_profile") settings.cpu_profile = parse_cpu(value);
        else if (key == "background_animations") settings.background_animations = parse_bool(value, settings.background_animations);
        else if (key == "power_saver") settings.power_saver = parse_bool(value, settings.power_saver);
    }

    if (!gpu_mode_found) settings.gpu_mode = settings.gpu_acceleration ? GpuMode::Balanced : GpuMode::Disabled;
    settings.gpu_acceleration = settings.gpu_mode != GpuMode::Disabled;
    if (!settings.gpu_acceleration) settings.renderer = Renderer::Software;
    return settings;
}

bool ConfigManager::save(const Settings& settings, std::string* error) const {
    std::error_code ec;
    const auto parent = file_path_.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            if (error != nullptr) *error = "No se pudo crear el directorio de configuración: " + ec.message();
            return false;
        }
    }

    auto temporary_path = file_path_;
    temporary_path += ".tmp";
    {
        std::ofstream output(temporary_path, std::ios::trunc);
        if (!output) {
            if (error != nullptr) *error = "No se pudo abrir el archivo temporal de configuración.";
            return false;
        }

        output << "# DeskPet configuration; generated automatically.\n"
               << "autostart=" << (settings.autostart ? "true" : "false") << '\n'
               << "gpu_acceleration=" << (settings.gpu_mode != GpuMode::Disabled ? "true" : "false") << '\n'
               << "gpu_mode=" << to_string(settings.gpu_mode) << '\n'
               << "gpu_memory_limit_mib=30\n"
               << "renderer=" << to_string(settings.gpu_acceleration ? settings.renderer : Renderer::Software) << '\n'
               << "fps=" << parse_fps(std::to_string(settings.fps)) << '\n'
               << "memory_profile=" << to_string(settings.memory_profile) << '\n'
               << "animation_quality=" << to_string(settings.animation_quality) << '\n'
               << "random_appearance=" << (settings.random_appearance ? "true" : "false") << '\n'
               << "notifications=" << (settings.notifications ? "true" : "false") << '\n'
               << "language=" << to_string(settings.language) << '\n'
               << "appearance_frequency=" << to_string(settings.appearance_frequency) << '\n'
               << "movement_style=" << to_string(settings.movement_style) << '\n'
               << "visible_duration_seconds=" << parse_duration(std::to_string(settings.visible_duration_seconds)) << '\n'
               << "idle_behavior=" << to_string(settings.idle_behavior) << '\n'
               << "cursor_interaction=" << (settings.cursor_interaction ? "true" : "false") << '\n'
               << "multiple_pets=" << (settings.multiple_pets ? "true" : "false") << '\n'
               << "screen_edge=" << to_string(settings.screen_edge) << '\n'
               << "multi_monitor=" << (settings.multi_monitor ? "true" : "false") << '\n'
               << "always_on_top=" << (settings.always_on_top ? "true" : "false") << '\n'
               << "hide_fullscreen=" << (settings.hide_fullscreen ? "true" : "false") << '\n'
               << "pause_when_locked=" << (settings.pause_when_locked ? "true" : "false") << '\n'
               << "hide_when_steam_game_running=" << (settings.hide_when_steam_game_running ? "true" : "false") << '\n'
               << "cpu_profile=" << to_string(settings.cpu_profile) << '\n'
               << "background_animations=" << (settings.background_animations ? "true" : "false") << '\n'
               << "power_saver=" << (settings.power_saver ? "true" : "false") << '\n';
        output.flush();
        if (!output) {
            if (error != nullptr) *error = "Error al escribir la configuración.";
            output.close();
            std::filesystem::remove(temporary_path, ec);
            return false;
        }
    }

#if defined(_WIN32)
    if (MoveFileExW(temporary_path.c_str(), file_path_.c_str(),
                    MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) == 0) {
        const std::error_code move_error{static_cast<int>(GetLastError()), std::system_category()};
        if (error != nullptr) *error = "No se pudo guardar la configuración: " + move_error.message();
        std::filesystem::remove(temporary_path, ec);
        return false;
    }
#else
    std::filesystem::rename(temporary_path, file_path_, ec);
    if (ec) {
        if (error != nullptr) *error = "No se pudo guardar la configuración: " + ec.message();
        std::filesystem::remove(temporary_path, ec);
        return false;
    }
#endif
    return true;
}

std::filesystem::path ConfigManager::default_file_path() {
#if defined(_WIN32)
    const std::string app_data = environment_value("APPDATA");
    if (!app_data.empty()) return std::filesystem::path{app_data} / "DeskPet" / "config.ini";
    const std::string profile = environment_value("USERPROFILE");
    if (!profile.empty()) return std::filesystem::path{profile} / "AppData" / "Roaming" / "DeskPet" / "config.ini";
    return std::filesystem::current_path() / "config.ini";
#else
    const std::string xdg = environment_value("XDG_CONFIG_HOME");
    if (!xdg.empty() && std::filesystem::path{xdg}.is_absolute()) {
        return std::filesystem::path{xdg} / "deskpet" / "config.ini";
    }
    const std::string home = environment_value("HOME");
    if (!home.empty()) return std::filesystem::path{home} / ".config" / "deskpet" / "config.ini";
    return std::filesystem::current_path() / "config" / "deskpet" / "config.ini";
#endif
}

Language ConfigManager::detect_language() {
#if defined(_WIN32)
    wchar_t locale_name[LOCALE_NAME_MAX_LENGTH]{};
    if (GetUserDefaultLocaleName(locale_name, LOCALE_NAME_MAX_LENGTH) > 0) {
        const std::wstring locale{locale_name};
        if (locale.rfind(L"en", 0) == 0) return Language::English;
        if (locale.rfind(L"es", 0) == 0) return Language::Spanish;
    }
#else
    std::string locale = environment_value("LC_ALL");
    if (locale.empty()) locale = environment_value("LC_MESSAGES");
    if (locale.empty()) locale = environment_value("LANG");
    if (locale.rfind("en", 0) == 0) return Language::English;
    if (locale.rfind("es", 0) == 0) return Language::Spanish;
#endif
    return Language::Spanish;
}

} // namespace deskpet::config
