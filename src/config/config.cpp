#include "deskpet/config/config.hpp"

namespace deskpet::config {

Settings Settings::defaults() noexcept {
    Settings settings{};
    settings.language = Language::Spanish;
    return settings;
}

std::string to_string(Renderer value) {
    return value == Renderer::Gpu ? "gpu" : "software";
}

std::string to_string(MemoryProfile value) {
    switch (value) {
    case MemoryProfile::Balanced: return "balanced";
    case MemoryProfile::High: return "high";
    case MemoryProfile::Low: return "low";
    }
    return "low";
}

std::string to_string(AnimationQuality value) {
    switch (value) {
    case AnimationQuality::Low: return "low";
    case AnimationQuality::High: return "high";
    case AnimationQuality::Normal: return "normal";
    }
    return "normal";
}

std::string to_string(Language value) {
    return value == Language::English ? "en" : "es";
}

} // namespace deskpet::config
