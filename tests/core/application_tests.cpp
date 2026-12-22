#include "deskpet/core/application.hpp"

#include <iostream>
#include <string_view>

namespace {

[[nodiscard]] bool check(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        return false;
    }
    return true;
}

} // namespace

int main() {
    const deskpet::core::Application application{};
    bool passed = true;
    passed &= check(application.name() == "DeskPet", "application name");
    passed &= check(application.version() == "0.1.0", "application version");

    if (!passed) {
        return 1;
    }

    std::cout << "All DeskPet core tests passed.\n";
    return 0;
}
