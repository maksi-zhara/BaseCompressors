#include "basecompressors/basecompressors.hpp"

#ifndef BASECOMPRESSORS_VERSION
#define BASECOMPRESSORS_VERSION "0.0.0"
#endif

namespace basecompressors {

std::string_view version() noexcept {
    return BASECOMPRESSORS_VERSION;
}

}  // namespace basecompressors
