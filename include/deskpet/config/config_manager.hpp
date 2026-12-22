#pragma once

#include "deskpet/config/config.hpp"

#include <filesystem>
#include <string>

namespace deskpet::config {

class ConfigManager final {
public:
    explicit ConfigManager(std::filesystem::path file_path);

    [[nodiscard]] const std::filesystem::path& file_path() const noexcept;
    [[nodiscard]] Settings load() const;
    [[nodiscard]] bool save(const Settings& settings, std::string* error = nullptr) const;

    [[nodiscard]] static std::filesystem::path default_file_path();
    [[nodiscard]] static Language detect_language() noexcept;

private:
    std::filesystem::path file_path_;
};

} // namespace deskpet::config
