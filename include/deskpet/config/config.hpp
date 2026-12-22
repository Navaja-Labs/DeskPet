#pragma once
#include <string>
namespace deskpet::config {
enum class Renderer { Software, Gpu };
enum class GpuMode { Automatic, Efficient, Balanced, Performance, Disabled };
enum class MemoryProfile { Low, Balanced, High };
enum class AnimationQuality { Low, Normal, High };
enum class Language { Spanish, English };
enum class AppearanceFrequency { Rare, Normal, Frequent };
enum class MovementStyle { Calm, Normal, Active };
enum class IdleBehavior { Rest, Explore, Sleep };
enum class ScreenEdge { Any, Left, Right, Top, Bottom };
enum class CpuProfile { Reduced, Normal };
struct Settings final {
 bool autostart{true}; bool gpu_acceleration{true}; Renderer renderer{Renderer::Gpu}; GpuMode gpu_mode{GpuMode::Automatic}; int fps{24};
 MemoryProfile memory_profile{MemoryProfile::Low}; AnimationQuality animation_quality{AnimationQuality::Normal};
 bool random_appearance{true}; bool notifications{false}; Language language{Language::Spanish};
 AppearanceFrequency appearance_frequency{AppearanceFrequency::Normal}; MovementStyle movement_style{MovementStyle::Normal};
 int visible_duration_seconds{10}; IdleBehavior idle_behavior{IdleBehavior::Rest}; bool cursor_interaction{true}; bool multiple_pets{false};
 ScreenEdge screen_edge{ScreenEdge::Any}; bool multi_monitor{true}; bool always_on_top{true}; bool hide_fullscreen{true}; bool pause_when_locked{true}; bool hide_when_steam_game_running{true};
 CpuProfile cpu_profile{CpuProfile::Reduced}; bool background_animations{false}; bool power_saver{false};
 [[nodiscard]] static Settings defaults() noexcept;
};
[[nodiscard]] std::string to_string(Renderer);
[[nodiscard]] std::string to_string(GpuMode);
[[nodiscard]] std::string to_string(MemoryProfile);
[[nodiscard]] std::string to_string(AnimationQuality);
[[nodiscard]] std::string to_string(Language);
[[nodiscard]] std::string to_string(AppearanceFrequency);
[[nodiscard]] std::string to_string(MovementStyle);
[[nodiscard]] std::string to_string(IdleBehavior);
[[nodiscard]] std::string to_string(ScreenEdge);
[[nodiscard]] std::string to_string(CpuProfile);
}