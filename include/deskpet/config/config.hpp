#pragma once

#include <string>

namespace deskpet::config {

enum class Renderer { Software, Gpu };
enum class MemoryProfile { Low, Balanced, High };
enum class AnimationQuality { Low, Normal, High };
enum class Language { Spanish, English };

struct Settings final {
    bool autostart{true};
    bool gpu_acceleration{false};
    Renderer renderer{Renderer::Software};
    int fps{24};
    MemoryProfile memory_profile{MemoryProfile::Low};
    AnimationQuality animation_quality{AnimationQuality::Normal};
    bool random_appearance{true};
    bool notifications{false};
    Language language{Language::Spanish};

    [[nodiscard]] static Settings defaults() noexcept;
};

[[nodiscard]] std::string to_string(Renderer value);
[[nodiscard]] std::string to_string(MemoryProfile value);
[[nodiscard]] std::string to_string(AnimationQuality value);
[[nodiscard]] std::string to_string(Language value);

} // namespace deskpet::config
