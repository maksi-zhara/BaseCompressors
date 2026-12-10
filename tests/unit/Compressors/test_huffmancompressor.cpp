#include <catch2/catch_test_macros.hpp>

#include "basecompressors/Compressors/HuffmanCompressor.hpp"
#include "basecompressors/Descriptors/StringDescriptor.hpp"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace {

// The compressor under test is a singleton; GetInstance is a template, so the
// type has to be spelled out explicitly.
basecompressors::HuffmanCompressor& Huffman() {
    return basecompressors::HuffmanCompressor::GetInstance<basecompressors::HuffmanCompressor>();
}

// Runs the compressor under test on `input` and returns the raw output bytes.
std::string Compress(const std::string& input) {
    basecompressors::StringDescriptor input_descr(input);
    basecompressors::StringDescriptor output_descr;
    Huffman().Compress(input_descr, output_descr);
    return output_descr.GetStdString();
}

// Runs the decompressor under test on `input` and returns the raw output bytes.
std::string Decompress(const std::string& input) {
    basecompressors::StringDescriptor input_descr(input);
    basecompressors::StringDescriptor output_descr;
    Huffman().Decompress(input_descr, output_descr);
    return output_descr.GetStdString();
}

// A full compress -> decompress cycle.
std::string RoundTrip(const std::string& input) {
    return Decompress(Compress(input));
}

// Reads back the little-endian payload size stored in a compressed header.
std::uint64_t HeaderSize(const std::string& packed) {
    std::uint64_t size = 0;
    for (std::size_t i = 0; i < 8; ++i) {
        size |= static_cast<std::uint64_t>(static_cast<unsigned char>(packed[i])) << (8 * i);
    }
    return size;
}

// `count` copies of `symbol`.
std::string Repeat(char symbol, std::size_t count) {
    return std::string(count, symbol);
}

}  // namespace

// ---------------------------------------------------------------------------
// Round trips
// ---------------------------------------------------------------------------

TEST_CASE("Round trip empty") {
    REQUIRE(Decompress(Compress("")) == "");
}

TEST_CASE("Round trip single symbol") {
    REQUIRE(RoundTrip("A") == "A");
}

TEST_CASE("Round trip a short word") {
    REQUIRE(RoundTrip("hello") == "hello");
}

TEST_CASE("Round trip a long run") {
    REQUIRE(RoundTrip(Repeat('A', 10000)) == Repeat('A', 10000));
}

TEST_CASE("Round trip all 256 byte values") {
    std::string input;
    for (int value = 0; value < 256; ++value) {
        input.push_back(static_cast<char>(value));
    }
    REQUIRE(RoundTrip(input) == input);
}

TEST_CASE("Round trip skewed distribution") {
    const std::string input = Repeat('a', 500) + Repeat('b', 120) + Repeat('c', 30) + "xyz";
    REQUIRE(RoundTrip(input) == input);
}

TEST_CASE("Round trip with embedded nulls") {
    const std::string input{"a\0b\0\0c", 6};
    REQUIRE(RoundTrip(input) == input);
}

TEST_CASE("Round trip a longer text") {
    std::string input;
    for (int i = 0; i < 1000; ++i) {
        input += "the quick brown fox jumps over the lazy dog ";
    }
    REQUIRE(RoundTrip(input) == input);
}

// ---------------------------------------------------------------------------
// Format
// ---------------------------------------------------------------------------

TEST_CASE("Compress empty produces empty output") {
    REQUIRE(Compress("") == "");
}

TEST_CASE("Compress writes the payload size into the header") {
    const std::string input = "ABRACADABRA";
    const std::string packed = Compress(input);
    REQUIRE(packed.size() >= 8);
    REQUIRE(HeaderSize(packed) == input.size());
}

TEST_CASE("Compress skips unused symbols in the header") {
    // Only 'A' occurs, so exactly one code length must be non-zero.
    const std::string packed = Compress(Repeat('A', 16));
    std::size_t used = 0;
    for (std::size_t i = 8; i < 8 + 256; ++i) {
        if (packed[i] != '\0') {
            ++used;
        }
    }
    REQUIRE(used == 1);
}

TEST_CASE("Compress is self-describing and repeatable") {
    const std::string input = "mississippi";
    REQUIRE(Compress(input) == Compress(input));
}

// ---------------------------------------------------------------------------
// Malformed input
// ---------------------------------------------------------------------------

TEST_CASE("Decompress rejects a truncated header") {
    REQUIRE_THROWS_AS(Decompress("short"), std::runtime_error);
}

TEST_CASE("Decompress rejects a truncated body") {
    const std::string packed = Compress("hello world");
    const std::string truncated = packed.substr(0, packed.size() - 1);
    // The header still claims a non-zero payload, but the bits are short.
    REQUIRE_THROWS_AS(Decompress(truncated), std::runtime_error);
}
