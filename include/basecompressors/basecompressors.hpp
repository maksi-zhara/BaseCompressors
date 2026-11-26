#pragma once

#include <string_view>

namespace basecompressors {

/// Library version in the form "major.minor.patch".
[[nodiscard]] std::string_view version() noexcept;

}  // namespace basecompressors
