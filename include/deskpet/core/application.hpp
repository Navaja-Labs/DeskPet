#pragma once

#include <string_view>

namespace deskpet::core {

class Application final {
public:
    [[nodiscard]] std::string_view name() const noexcept;
    [[nodiscard]] std::string_view version() const noexcept;
};

} // namespace deskpet::core
