#include <catch2/catch_test_macros.hpp>

#include "basecompressors/Descriptors/IDataDescriptor.hpp"
#include "basecompressors/Descriptors/StringDescriptor.hpp"

#include <string>

using namespace basecompressors;

TEST_CASE("StringDescriptor is empty and open by default", "[stringdescriptor]") {
    StringDescriptor descriptor;
    REQUIRE(descriptor.isOpen());
    REQUIRE(descriptor.GetStdString().empty());
}

TEST_CASE("StringDescriptor can be constructed from a string", "[stringdescriptor]") {
    StringDescriptor descriptor(std::string("initial data"));
    REQUIRE(descriptor.isOpen());
    REQUIRE(descriptor.GetStdString() == "initial data");
}

TEST_CASE("StringDescriptor append returns the number of bytes written", "[stringdescriptor]") {
    StringDescriptor descriptor;

    REQUIRE(descriptor.append("foo", 3) == 3);
    REQUIRE(descriptor.append("bar", 3) == 3);
    REQUIRE(descriptor.GetStdString() == "foobar");
}

TEST_CASE("StringDescriptor append ignores empty input", "[stringdescriptor]") {
    StringDescriptor descriptor("seed");
    REQUIRE(descriptor.append(nullptr, 4) == 0);
    REQUIRE(descriptor.append("x", 0) == 0);
    REQUIRE(descriptor.GetStdString() == "seed");
}

TEST_CASE("StringDescriptor read advances and stops at end", "[stringdescriptor]") {
    StringDescriptor descriptor(std::string("abcdef"));

    char buffer[8] = {};
    REQUIRE(descriptor.read(buffer, 4) == 4);
    REQUIRE(std::string(buffer, 4) == "abcd");
    REQUIRE(descriptor.read(buffer, 4) == 2);
    REQUIRE(std::string(buffer, 2) == "ef");
    REQUIRE(descriptor.read(buffer, 4) == 0);
}

TEST_CASE("StringDescriptor readAll returns only the remaining bytes", "[stringdescriptor]") {
    StringDescriptor descriptor(std::string("0123456789"));

    char buffer[16] = {};
    REQUIRE(descriptor.read(buffer, 3) == 3);

    const auto read = descriptor.readAll(buffer);
    REQUIRE(read == 7);
    REQUIRE(std::string(buffer, read) == "3456789");
    REQUIRE(descriptor.readAll(buffer) == 0);
}

TEST_CASE("StringDescriptor read rejects null buffer and zero length", "[stringdescriptor]") {
    StringDescriptor descriptor(std::string("data"));

    char buffer[8] = {};
    REQUIRE(descriptor.read(nullptr, 4) == 0);
    REQUIRE(descriptor.read(buffer, 0) == 0);
    REQUIRE(descriptor.readAll(nullptr) == 0);
}

TEST_CASE("StringDescriptor write overwrites at offset", "[stringdescriptor]") {
    StringDescriptor descriptor(std::string("abcdef"));

    REQUIRE(descriptor.write("XY", 2, 2) == 2);
    REQUIRE(descriptor.GetStdString() == "abXYef");
}

TEST_CASE("StringDescriptor write past the end extends with zero bytes", "[stringdescriptor]") {
    StringDescriptor descriptor;

    REQUIRE(descriptor.write("abc", 3, 0) == 3);
    REQUIRE(descriptor.write("Z", 1, 5) == 1);
    REQUIRE(descriptor.GetStdString() == std::string("abc\0\0Z", 6));
}

TEST_CASE("StringDescriptor write ignores empty input", "[stringdescriptor]") {
    StringDescriptor descriptor(std::string("abc"));
    REQUIRE(descriptor.write(nullptr, 1, 0) == 0);
    REQUIRE(descriptor.write("x", 0, 0) == 0);
    REQUIRE(descriptor.GetStdString() == "abc");
}

TEST_CASE("StringDescriptor close is a no-op and keeps the data", "[stringdescriptor]") {
    StringDescriptor descriptor(std::string("keep me"));
    descriptor.close();

    REQUIRE(descriptor.isOpen());
    REQUIRE(descriptor.GetStdString() == "keep me");
}

TEST_CASE("StringDescriptor reads through a const reference", "[stringdescriptor]") {
    StringDescriptor mutableDescriptor(std::string("payload"));
    const StringDescriptor& descriptor = mutableDescriptor;

    char buffer[8] = {};
    REQUIRE(descriptor.read(buffer, 3) == 3);
    REQUIRE(std::string(buffer, 3) == "pay");

    const auto read = descriptor.readAll(buffer);
    REQUIRE(read == 4);
    REQUIRE(std::string(buffer, read) == "load");
}

TEST_CASE("StringDescriptor works through the IDataDescriptor interface", "[stringdescriptor]") {
    StringDescriptor input(std::string("hello"));
    StringDescriptor output;

    const IDataDescriptor& source = input;
    IDataDescriptor& sink = output;

    char buffer[8] = {};
    const auto read = source.readAll(buffer);
    REQUIRE(read == 5);
    REQUIRE(sink.append(buffer, read) == read);

    REQUIRE(output.GetStdString() == "hello");
}
