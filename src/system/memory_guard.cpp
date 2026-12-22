#include "deskpet/system/memory_guard.hpp"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <string>
#include <system_error>

#if defined(_WIN32)
#define NOMINMAX
#include <windows.h>
#endif

namespace deskpet::system {
namespace {
constexpr std::uint64_t mib = 1024ULL * 1024ULL;
constexpr std::uint64_t minimum_threshold = 256ULL * mib;

[[nodiscard]] std::string env(const char* name) {
    const char* value = std::getenv(name);
    return value == nullptr ? std::string{} : std::string{value};
}
} // namespace

MemoryPressureMonitor::MemoryPressureMonitor(unsigned required_consecutive_samples) noexcept
    : required_samples_(std::max(1U, required_consecutive_samples)) {}

bool MemoryPressureMonitor::is_low_memory(const MemorySnapshot& snapshot) noexcept {
    if (!snapshot.valid()) return false;
    const std::uint64_t percentage_threshold = snapshot.total_bytes / 20U;
    const std::uint64_t threshold = std::max(minimum_threshold, percentage_threshold);
    return snapshot.available_bytes <= threshold;
}

bool MemoryPressureMonitor::observe(const MemorySnapshot& snapshot) noexcept {
    if (!is_low_memory(snapshot)) {
        reset();
        return false;
    }
    if (consecutive_low_samples_ < required_samples_) ++consecutive_low_samples_;
    return consecutive_low_samples_ >= required_samples_;
}

void MemoryPressureMonitor::reset() noexcept { consecutive_low_samples_ = 0U; }
unsigned MemoryPressureMonitor::consecutive_low_samples() const noexcept { return consecutive_low_samples_; }

MemorySnapshot MemoryPressureMonitor::read_system_memory() noexcept {
    MemorySnapshot snapshot{};
#if defined(_WIN32)
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status) != 0) {
        snapshot.total_bytes = status.ullTotalPhys;
        snapshot.available_bytes = status.ullAvailPhys;
    }
#elif defined(__linux__)
    std::ifstream input{"/proc/meminfo"};
    std::string key;
    std::uint64_t value = 0U;
    std::string unit;
    while (input >> key >> value >> unit) {
        if (key == "MemTotal:") snapshot.total_bytes = value * 1024ULL;
        else if (key == "MemAvailable:") snapshot.available_bytes = value * 1024ULL;
        if (snapshot.total_bytes > 0U && snapshot.available_bytes > 0U) break;
        std::string remainder;
        std::getline(input, remainder);
    }
#endif
    return snapshot;
}

std::filesystem::path ShutdownNotice::default_file_path() {
#if defined(_WIN32)
    std::string base = env("LOCALAPPDATA");
    if (base.empty()) base = env("APPDATA");
    if (base.empty()) base = std::filesystem::current_path().string();
    return std::filesystem::path{base} / "DeskPet" / "last_exit_reason.txt";
#else
    std::string base = env("XDG_STATE_HOME");
    if (base.empty() || !std::filesystem::path{base}.is_absolute()) {
        const std::string home = env("HOME");
        base = home.empty() ? std::filesystem::current_path().string() : home + "/.local/state";
    }
    return std::filesystem::path{base} / "deskpet" / "last_exit_reason.txt";
#endif
}

bool ShutdownNotice::write_low_memory(const std::filesystem::path& path, std::string* error) {
    std::error_code ec;
    if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path(), ec);
    if (ec) {
        if (error != nullptr) *error = "No se pudo crear el directorio del aviso: " + ec.message();
        return false;
    }
    auto temporary = path;
    temporary += ".tmp";
    {
        std::ofstream output{temporary, std::ios::trunc};
        if (!output) {
            if (error != nullptr) *error = "No se pudo guardar el motivo del cierre.";
            return false;
        }
        output << "low_memory\n";
        output.flush();
        if (!output) {
            if (error != nullptr) *error = "No se pudo escribir el motivo del cierre.";
            output.close();
            std::filesystem::remove(temporary, ec);
            return false;
        }
    }
    std::filesystem::rename(temporary, path, ec);
    if (ec) {
        std::filesystem::remove(temporary, ec);
        if (error != nullptr) *error = "No se pudo finalizar el aviso de cierre.";
        return false;
    }
    return true;
}

std::optional<std::string> ShutdownNotice::consume(const std::filesystem::path& path) {
    std::ifstream input{path};
    if (!input) return std::nullopt;
    std::string reason;
    std::getline(input, reason);
    input.close();
    std::error_code ec;
    std::filesystem::remove(path, ec);
    if (reason == "low_memory") return std::string{"low_memory"};
    return std::nullopt;
}

} // namespace deskpet::system
