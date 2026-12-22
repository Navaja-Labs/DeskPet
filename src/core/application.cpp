#include "deskpet/core/application.hpp"

namespace deskpet::core {

std::string_view Application::name() const noexcept {
    return "DeskPet";
}

std::string_view Application::version() const noexcept {
    return "0.1.0";
}

} // namespace deskpet::core
