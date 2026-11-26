#include <catch2/catch_test_macros.hpp>

#include "basecompressors/Compressors/RLECompressor.hpp"
#include "basecompressors/Descriptors/StringDescriptor.hpp"

#include <cstddef>
#include <string>

namespace {

// The compressor under test is a singleton; GetInstance is a template, so the
// type has to be spelled out explicitly.
basecompressors::RLECompressor& Rle() {
    return basecompressors::RLECompressor::GetInstance<basecompressors::RLECompressor>();
}

// Runs the compressor under test on `input` and returns the raw output bytes.
std::string Compress(const std::string& input) {
    basecompressors::StringDescriptor input_descr(input);
    basecompressors::StringDescriptor output_descr;
    Rle().Compress(input_descr, output_descr);
    return output_descr.GetStdString();
}

// Runs the decompressor under test on `input` and returns the raw output bytes.
std::string Decompress(const std::string& input) {
    basecompressors::StringDescriptor input_descr(input);
    basecompressors::StringDescriptor output_descr;
    Rle().Decompress(input_descr, output_descr);
    return output_descr.GetStdString();
}

// One (symbol, count) pair exactly as the RLE format stores it.
std::string Pair(char symbol, unsigned count) {
    return std::string{symbol, static_cast<char>(count)};
}

// `count` copies of `symbol`.
std::string Repeat(char symbol, std::size_t count) {
    return std::string(count, symbol);
}

}  // namespace

// ---------------------------------------------------------------------------
// Compress
// ---------------------------------------------------------------------------

TEST_CASE("Compress Empty") {
    REQUIRE(Compress("") == "");
}

TEST_CASE("Compress 7*A") {
    REQUIRE(Compress(Repeat('A', 7)) == Pair('A', 7));
}

TEST_CASE("Compress 300*A") {
    REQUIRE(Compress(Repeat('A', 300)) == Pair('A', 255) + Pair('A', 45));
}

TEST_CASE("Compress AAABAABB") {
    REQUIRE(Compress("AAABAABB") == Pair('A', 3) + Pair('B', 1) + Pair('A', 2) + Pair('B', 2));
}

TEST_CASE("Compress single character") {
    REQUIRE(Compress("A") == Pair('A', 1));
}

TEST_CASE("Compress run of exactly 255") {
    REQUIRE(Compress(Repeat('A', 255)) == Pair('A', 255));
}

TEST_CASE("Compress run of exactly 256 splits into two pairs") {
    REQUIRE(Compress(Repeat('A', 256)) == Pair('A', 255) + Pair('A', 1));
}

TEST_CASE("Compress all symbols different") {
    REQUIRE(Compress("ABCDE") == Pair('A', 1) + Pair('B', 1) + Pair('C', 1) + Pair('D', 1) + Pair('E', 1));
}

TEST_CASE("Compress alternating symbols") {
    REQUIRE(Compress("ABAB") == Pair('A', 1) + Pair('B', 1) + Pair('A', 1) + Pair('B', 1));
}

TEST_CASE("Compress classic example") {
    const std::string input = Repeat('W', 12) + "B" + Repeat('W', 12) + Repeat('B', 3) + Repeat('W', 24) + "B";
    const std::string expected =
        Pair('W', 12) + Pair('B', 1) + Pair('W', 12) + Pair('B', 3) + Pair('W', 24) + Pair('B', 1);
    REQUIRE(Compress(input) == expected);
}

// ---------------------------------------------------------------------------
// Decompress
// ---------------------------------------------------------------------------

TEST_CASE("Decompress Empty") {
    REQUIRE(Decompress("") == "");
}

TEST_CASE("Decompress 7*A") {
    REQUIRE(Decompress(Pair('A', 7)) == Repeat('A', 7));
}

TEST_CASE("Decompress 300*A") {
    REQUIRE(Decompress(Pair('A', 255) + Pair('A', 45)) == Repeat('A', 300));
}

TEST_CASE("Decompress AAABAABB") {
    REQUIRE(Decompress(Pair('A', 3) + Pair('B', 1) + Pair('A', 2) + Pair('B', 2)) == "AAABAABB");
}

TEST_CASE("Decompress single pair") {
    REQUIRE(Decompress(Pair('A', 1)) == "A");
}

TEST_CASE("Decompress count of exactly 255") {
    REQUIRE(Decompress(Pair('A', 255)) == Repeat('A', 255));
}

TEST_CASE("Decompress all symbols different") {
    REQUIRE(Decompress(Pair('A', 1) + Pair('B', 1) + Pair('C', 1) + Pair('D', 1) + Pair('E', 1)) == "ABCDE");
}

TEST_CASE("Decompress alternating symbols") {
    REQUIRE(Decompress(Pair('A', 1) + Pair('B', 1) + Pair('A', 1) + Pair('B', 1)) == "ABAB");
}

TEST_CASE("Decompress classic example") {
    const std::string input =
        Pair('W', 12) + Pair('B', 1) + Pair('W', 12) + Pair('B', 3) + Pair('W', 24) + Pair('B', 1);
    const std::string expected = Repeat('W', 12) + "B" + Repeat('W', 12) + Repeat('B', 3) + Repeat('W', 24) + "B";
    REQUIRE(Decompress(input) == expected);
}
