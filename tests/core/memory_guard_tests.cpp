#include "deskpet/system/memory_guard.hpp"

#include <filesystem>
#include <iostream>
#include <string>

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << "FAIL: " << message << '\\n';
    return condition;
}
}

int main() {
    using deskpet::system::MemoryPressureMonitor;
    using deskpet::system::MemorySnapshot;
    using deskpet::system::ShutdownNotice;
    constexpr std::uint64_t mib = 1024ULL * 1024ULL;
    bool ok = true;

    MemoryPressureMonitor monitor{3U};
    const MemorySnapshot low{200U * mib, 8ULL * 1024ULL * mib};
    const MemorySnapshot healthy{2ULL * 1024ULL * mib, 8ULL * 1024ULL * mib};
    ok &= check(!monitor.observe(low), "first low sample must not trigger shutdown");
    ok &= check(!monitor.observe(low), "second low sample must not trigger shutdown");
    ok &= check(monitor.observe(low), "third consecutive low sample triggers graceful shutdown request");
    ok &= check(!monitor.observe(healthy) && monitor.consecutive_low_samples() == 0U,
                "healthy memory resets pressure counter");
    ok &= check(!MemoryPressureMonitor::is_low_memory({0U, 0U}), "invalid snapshot is ignored");

    const auto directory = std::filesystem::temp_directory_path() / "deskpet-memory-guard-tests";
    std::error_code ec;
    std::filesystem::remove_all(directory, ec);
    const auto marker = directory / "last_exit_reason.txt";
    std::string error;
    ok &= check(ShutdownNotice::write_low_memory(marker, &error), "write low-memory shutdown notice");
    const auto reason = ShutdownNotice::consume(marker);
    ok &= check(reason.has_value() && *reason == "low_memory", "consume low-memory shutdown notice");
    ok &= check(!ShutdownNotice::consume(marker).has_value(), "notice is shown only once");
    std::filesystem::remove_all(directory, ec);
    return ok ? 0 : 1;
}
