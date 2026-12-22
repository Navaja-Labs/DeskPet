#include "deskpet/config/config.hpp"
namespace deskpet::config {
Settings Settings::defaults() noexcept { return Settings{}; }
std::string to_string(Renderer v){return v==Renderer::Gpu?"gpu":"software";}
std::string to_string(GpuMode v){switch(v){case GpuMode::Automatic:return "automatic";case GpuMode::Efficient:return "efficient";case GpuMode::Balanced:return "balanced";case GpuMode::Performance:return "performance";case GpuMode::Disabled:return "disabled";}return "automatic";}
std::string to_string(MemoryProfile v){switch(v){case MemoryProfile::Low:return "low";case MemoryProfile::Balanced:return "balanced";case MemoryProfile::High:return "high";}return "low";}
std::string to_string(AnimationQuality v){switch(v){case AnimationQuality::Low:return "low";case AnimationQuality::Normal:return "normal";case AnimationQuality::High:return "high";}return "normal";}
std::string to_string(Language v){return v==Language::English?"en":"es";}
std::string to_string(AppearanceFrequency v){switch(v){case AppearanceFrequency::Rare:return "rare";case AppearanceFrequency::Normal:return "normal";case AppearanceFrequency::Frequent:return "frequent";}return "normal";}
std::string to_string(MovementStyle v){switch(v){case MovementStyle::Calm:return "calm";case MovementStyle::Normal:return "normal";case MovementStyle::Active:return "active";}return "normal";}
std::string to_string(IdleBehavior v){switch(v){case IdleBehavior::Rest:return "rest";case IdleBehavior::Explore:return "explore";case IdleBehavior::Sleep:return "sleep";}return "rest";}
std::string to_string(ScreenEdge v){switch(v){case ScreenEdge::Any:return "any";case ScreenEdge::Left:return "left";case ScreenEdge::Right:return "right";case ScreenEdge::Top:return "top";case ScreenEdge::Bottom:return "bottom";}return "any";}
std::string to_string(CpuProfile v){return v==CpuProfile::Normal?"normal":"reduced";}
}