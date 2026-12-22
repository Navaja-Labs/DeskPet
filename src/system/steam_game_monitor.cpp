#include "deskpet/system/steam_game_monitor.hpp"

#include <charconv>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

#if defined(__linux__)
#include <unistd.h>
#endif

namespace deskpet::system {
namespace {

[[nodiscard]] bool positive_integer(std::string_view value) {
    unsigned long long parsed = 0;
    const auto result = std::from_chars(value.data(), value.data() + value.size(), parsed);
    return result.ec == std::errc{} && result.ptr == value.data() + value.size() && parsed > 0;
}

#if defined(__linux__)
[[nodiscard]] std::string read_process_name(const std::filesystem::path& process_path) {
    std::ifstream input{process_path / "comm"};
    std::string name;
    std::getline(input, name);
    return name;
}

[[nodiscard]] std::string read_process_environment(const std::filesystem::path& process_path) {
    std::ifstream input{process_path / "environ", std::ios::binary};
    if (!input) return {};
    return {std::istreambuf_iterator<char>{input}, std::istreambuf_iterator<char>{}};
}

[[nodiscard]] bool is_steam_client_name(std::string name) {
    for (char& character : name)
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    return name == "steam" || name == "steamwebhelper";
}
#endif

} // namespace

bool SteamGameMonitor::has_game_id_environment(std::string_view environment) {
    std::size_t offset = 0;
    while (offset < environment.size()) {
        const std::size_t end = environment.find('\0', offset);
        const std::string_view entry = environment.substr(
            offset, end == std::string_view::npos ? environment.size() - offset : end - offset);
        constexpr std::string_view app_id = "SteamAppId=";
        constexpr std::string_view game_id = "SteamGameId=";
        if (entry.starts_with(app_id) && positive_integer(entry.substr(app_id.size()))) return true;
        if (entry.starts_with(game_id) && positive_integer(entry.substr(game_id.size()))) return true;
        if (end == std::string_view::npos) break;
        offset = end + 1;
    }
    return false;
}

SteamStatus SteamGameMonitor::detect() {
    SteamStatus status{};
#if defined(__linux__)
    status.detection_supported = true;
    const std::filesystem::path proc{"/proc"};
    std::error_code ec;
    if (!std::filesystem::is_directory(proc, ec)) return status;

    const auto own_pid = static_cast<std::uint64_t>(::getpid());
    for (std::filesystem::directory_iterator it{proc, ec}, end; !ec && it != end; it.increment(ec)) {
        const std::string pid_text = it->path().filename().string();
        if (!positive_integer(pid_text)) continue;

        std::uint64_t pid = 0;
        const auto parsed = std::from_chars(pid_text.data(), pid_text.data() + pid_text.size(), pid);
        if (parsed.ec != std::errc{} || pid == own_pid) continue;

        const std::string process_name = read_process_name(it->path());
        if (process_name.empty()) continue;
        if (is_steam_client_name(process_name)) status.client_running = true;

        if (status.game_running || is_steam_client_name(process_name)) continue;
        if (process_name == "gameoverlayui" || process_name == "steamservice") continue;

        const std::string environment = read_process_environment(it->path());
        if (!has_game_id_environment(environment)) continue;

        status.game_running = true;
        status.game_process_id = pid;
        status.game_process_name = process_name;
    }
#endif
    return status;
}

} // namespace deskpet::system
