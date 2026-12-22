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
    std::cout << "System information detection test passed.\n";
    return 0;
}
