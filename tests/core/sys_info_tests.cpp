#include "deskpet/system/sys_info.hpp"
#include "deskpet/system/gpu_policy.hpp"

#include <iostream>

int main() {
    const auto info = deskpet::system::SysInfo::detect();
    if (info.architecture.empty()) {
        std::cerr << "FAIL: architecture must have a fallback value\n";
        return 1;
    }
    if (deskpet::system::to_string(info.operating_system).empty()) {
        std::cerr << "FAIL: operating system name must not be empty\n";
        return 1;
    }
    using namespace deskpet::system;
    const auto at_threshold = gpu_runtime_policy(8ULL * bytes_per_gib);
    const auto above_threshold = gpu_runtime_policy(8ULL * bytes_per_gib + 1ULL);
    if (at_threshold.automatic_gpu_acceleration || at_threshold.use_gpu) {
        std::cerr << "FAIL: exactly 8 GiB must not enable automatic GPU acceleration\n";
        return 1;
    }
    if (!above_threshold.automatic_gpu_acceleration || !above_threshold.use_gpu) {
        std::cerr << "FAIL: more than 8 GiB must enable automatic GPU acceleration\n";
        return 1;
    }
    const auto disabled = gpu_runtime_policy(16ULL * bytes_per_gib, deskpet::config::GpuMode::Disabled);
    const auto efficient_override = gpu_runtime_policy(4ULL * bytes_per_gib, deskpet::config::GpuMode::Efficient);
    const auto no_adapter = gpu_runtime_policy(16ULL * bytes_per_gib, deskpet::config::GpuMode::Performance, true, false);
    const auto software_override = gpu_runtime_policy(16ULL * bytes_per_gib, deskpet::config::GpuMode::Performance, false);
    if (disabled.use_gpu || !efficient_override.use_gpu || software_override.use_gpu || no_adapter.use_gpu) {
        std::cerr << "FAIL: explicit GPU profiles must be respected\n";
        return 1;
    }
    if (at_threshold.memory_budget_bytes != 30ULL * bytes_per_mib ||
        above_threshold.memory_budget_bytes != 30ULL * bytes_per_mib ||
        disabled.memory_budget_bytes != 30ULL * bytes_per_mib ||
        efficient_override.memory_budget_bytes != 30ULL * bytes_per_mib ||
        software_override.memory_budget_bytes != 30ULL * bytes_per_mib ||
        no_adapter.memory_budget_bytes != 30ULL * bytes_per_mib) {
        std::cerr << "FAIL: GPU memory budget must remain capped at 30 MiB\n";
        return 1;
    }
    std::cout << "System information and GPU policy tests passed.\n";
    return 0;
}
