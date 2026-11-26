#include <catch2/catch_test_macros.hpp>

#include "basecompressors/basecompressors.hpp"

TEST_CASE("library reports a version", "[version]") {
    REQUIRE_FALSE(basecompressors::version().empty());
}
