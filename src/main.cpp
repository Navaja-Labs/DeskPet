#include "deskpet/core/application.hpp"

#include <iostream>

int main() {
    const deskpet::core::Application application{};

    std::cout << application.name() << " " << application.version()
              << " — infrastructure initialized\n";
    return 0;
}
