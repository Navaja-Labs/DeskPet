#pragma once

#include <cstdint>

namespace deskpet::system {

inline constexpr std::uint64_t bytes_per_mib = 1024ULL * 1024ULL;
inline constexpr std::uint64_t bytes_per_gib = 1024ULL * bytes_per_mib;
inline constexpr std::uint64_t gpu_auto_threshold_bytes = 8ULL * bytes_per_gib;
inline constexpr std::uint64_t gpu_memory_limit_bytes = 30ULL * bytes_per_mib;

struct GpuRuntimePolicy final {
    bool automatic_gpu_acceleration{false};
    std::uint64_t memory_budget_bytes{gpu_memory_limit_bytes};
};

// This is a conservative capability policy, not a renderer allocation.
// The renderer must enforce memory_budget_bytes before allocating GPU resources.
[[nodiscard]] constexpr GpuRuntimePolicy gpu_runtime_policy(
    std::uint64_t dedicated_vram_bytes) noexcept {
    return {
        dedicated_vram_bytes > gpu_auto_threshold_bytes,
        gpu_memory_limit_bytes
    };
}

} // namespace deskpet::system
