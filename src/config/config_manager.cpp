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

[[nodiscard]] Language parse_language(const std::string& value) {
    return value == "en" ? Language::English : Language::Spanish;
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
        else if (key == "renderer") settings.renderer = value == "gpu" ? Renderer::Gpu : Renderer::Software;
        else if (key == "fps") settings.fps = parse_fps(value);
        else if (key == "memory_profile") settings.memory_profile = parse_memory(value);
        else if (key == "animation_quality") settings.animation_quality = parse_quality(value);
        else if (key == "random_appearance") settings.random_appearance = parse_bool(value, settings.random_appearance);
        else if (key == "notifications") settings.notifications = parse_bool(value, settings.notifications);
        else if (key == "language") settings.language = parse_language(value);
    }

    // GPU rendering is never selected unless acceleration was explicitly enabled.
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
               << "gpu_acceleration=" << (settings.gpu_acceleration ? "true" : "false") << '\n'
               << "renderer=" << to_string(settings.gpu_acceleration ? settings.renderer : Renderer::Software) << '\n'
               << "fps=" << parse_fps(std::to_string(settings.fps)) << '\n'
               << "memory_profile=" << to_string(settings.memory_profile) << '\n'
               << "animation_quality=" << to_string(settings.animation_quality) << '\n'
               << "random_appearance=" << (settings.random_appearance ? "true" : "false") << '\n'
               << "notifications=" << (settings.notifications ? "true" : "false") << '\n'
               << "language=" << to_string(settings.language) << '\n';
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
