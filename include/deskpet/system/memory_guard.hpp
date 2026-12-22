#pragma once

#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>

namespace deskpet::system {

struct MemorySnapshot final {
    std::uint64_t available_bytes{0};
    std::uint64_t total_bytes{0};
    [[nodiscard]] bool valid() const noexcept { return total_bytes > 0U && available_bytes <= total_bytes; }
};

class MemoryPressureMonitor final {
public:
    explicit MemoryPressureMonitor(unsigned required_consecutive_samples = 3U) noexcept;
    [[nodiscard]] bool observe(const MemorySnapshot& snapshot) noexcept;
    void reset() noexcept;
    [[nodiscard]] unsigned consecutive_low_samples() const noexcept;

    [[nodiscard]] static bool is_low_memory(const MemorySnapshot& snapshot) noexcept;
    [[nodiscard]] static MemorySnapshot read_system_memory() noexcept;

private:
    unsigned required_samples_;
    unsigned consecutive_low_samples_{0U};
};

class ShutdownNotice final {
public:
    [[nodiscard]] static std::filesystem::path default_file_path();
    [[nodiscard]] static bool write_low_memory(const std::filesystem::path& path,
                                               std::string* error = nullptr);
    [[nodiscard]] static std::optional<std::string> consume(const std::filesystem::path& path);
};

} // namespace deskpet::system
