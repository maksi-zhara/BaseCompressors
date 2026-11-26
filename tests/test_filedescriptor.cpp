#include <catch2/catch_test_macros.hpp>

#include "basecompressors/Descriptors/FileDescriptor.hpp"
#include "basecompressors/Descriptors/IDataDescriptor.hpp"

#include <chrono>
#include <filesystem>
#include <string>

using namespace basecompressors;

namespace {

// Unique temporary file path, removed on destruction.
class TempFile {
public:
    TempFile() {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path = std::filesystem::temp_directory_path() /
               ("basecompressors_test_" + std::to_string(stamp) + ".bin");

        std::error_code ec;
        std::filesystem::remove(path, ec);
    }

    ~TempFile() {
        std::error_code ec;
        std::filesystem::remove(path, ec);
    }

    std::filesystem::path path;
};

// Reads the whole file through a read-only descriptor.
std::string readFile(const std::filesystem::path& path) {
    FileDescriptor descriptor(path, FileDescriptorMode::Read);
    std::string buffer(static_cast<std::size_t>(std::filesystem::file_size(path)), '\0');
    const auto read = descriptor.readAll(buffer.data());
    buffer.resize(read);
    return buffer;
}

}  // namespace

TEST_CASE("FileDescriptor creates the file and stores its mode", "[filedescriptor]") {
    TempFile file;
    REQUIRE_FALSE(std::filesystem::exists(file.path));

    FileDescriptor descriptor(file.path, FileDescriptorMode::ReadWrite);
    REQUIRE(descriptor.isOpen());
    REQUIRE(std::filesystem::exists(file.path));
    REQUIRE(descriptor.path() == file.path);
    REQUIRE(descriptor.mode() == FileDescriptorMode::ReadWrite);

    descriptor.close();
    REQUIRE_FALSE(descriptor.isOpen());
    descriptor.close();  // idempotent
}

TEST_CASE("FileDescriptor append returns the number of bytes written", "[filedescriptor]") {
    TempFile file;
    const std::string data = "Hello, compressors!";

    {
        FileDescriptor writer(file.path, FileDescriptorMode::Append);
        REQUIRE(writer.append(data.data(), data.size()) == data.size());
    }  // destructor must flush and close

    REQUIRE(readFile(file.path) == data);
}

TEST_CASE("FileDescriptor append mode keeps existing content", "[filedescriptor]") {
    TempFile file;
    {
        FileDescriptor writer(file.path, FileDescriptorMode::Append);
        REQUIRE(writer.append("foo", 3) == 3);
    }
    {
        FileDescriptor writer(file.path, FileDescriptorMode::Append);
        REQUIRE(writer.append("bar", 3) == 3);
    }
    REQUIRE(readFile(file.path) == "foobar");
}

TEST_CASE("FileDescriptor read advances and stops at end", "[filedescriptor]") {
    TempFile file;
    FileDescriptor descriptor(file.path, FileDescriptorMode::Read | FileDescriptorMode::Append);
    REQUIRE(descriptor.append("abcdef", 6) == 6);

    char buffer[8] = {};
    REQUIRE(descriptor.read(buffer, 4) == 4);
    REQUIRE(std::string(buffer, 4) == "abcd");
    REQUIRE(descriptor.read(buffer, 4) == 2);
    REQUIRE(std::string(buffer, 2) == "ef");
    REQUIRE(descriptor.read(buffer, 4) == 0);
}

TEST_CASE("FileDescriptor readAll returns only the remaining bytes", "[filedescriptor]") {
    TempFile file;
    FileDescriptor descriptor(file.path, FileDescriptorMode::Read | FileDescriptorMode::Append);
    REQUIRE(descriptor.append("0123456789", 10) == 10);

    char buffer[16] = {};
    REQUIRE(descriptor.read(buffer, 3) == 3);

    const auto read = descriptor.readAll(buffer);
    REQUIRE(read == 7);
    REQUIRE(std::string(buffer, read) == "3456789");
    REQUIRE(descriptor.readAll(buffer) == 0);
}

TEST_CASE("FileDescriptor write returns bytes written and overwrites at offset", "[filedescriptor]") {
    TempFile file;
    FileDescriptor descriptor(file.path, FileDescriptorMode::ReadWrite);
    REQUIRE(descriptor.write("abcdef", 6, 0) == 6);
    REQUIRE(descriptor.write("XY", 2, 2) == 2);

    char buffer[16] = {};
    const auto read = descriptor.readAll(buffer);
    REQUIRE(read == 6);
    REQUIRE(std::string(buffer, read) == "abXYef");
}

TEST_CASE("FileDescriptor write past the end extends the file", "[filedescriptor]") {
    TempFile file;
    FileDescriptor descriptor(file.path, FileDescriptorMode::ReadWrite);
    REQUIRE(descriptor.write("abc", 3, 0) == 3);
    REQUIRE(descriptor.write("Z", 1, 5) == 1);

    char buffer[16] = {};
    const auto read = descriptor.readAll(buffer);
    REQUIRE(read == 6);
    REQUIRE(std::string(buffer, read) == std::string("abc\0\0Z", 6));
}

TEST_CASE("FileDescriptor read-only refuses writes", "[filedescriptor]") {
    TempFile file;
    FileDescriptor reader(file.path, FileDescriptorMode::Read);
    REQUIRE(reader.append("x", 1) == 0);
    REQUIRE(reader.write("x", 1, 0) == 0);
    REQUIRE(readFile(file.path).empty());
}

TEST_CASE("FileDescriptor write-only refuses reads", "[filedescriptor]") {
    TempFile file;
    FileDescriptor writer(file.path, FileDescriptorMode::Write);

    char buffer[8] = {};
    REQUIRE(writer.read(buffer, sizeof(buffer)) == 0);
    REQUIRE(writer.readAll(buffer) == 0);
    REQUIRE(writer.write("data", 4, 0) == 4);
}

TEST_CASE("FileDescriptor ignores operations after close", "[filedescriptor]") {
    TempFile file;
    FileDescriptor descriptor(file.path, FileDescriptorMode::ReadWrite);
    descriptor.close();

    char buffer[8] = {};
    REQUIRE(descriptor.read(buffer, sizeof(buffer)) == 0);
    REQUIRE(descriptor.readAll(buffer) == 0);
    REQUIRE(descriptor.append("x", 1) == 0);
    REQUIRE(descriptor.write("x", 1, 0) == 0);
    REQUIRE_FALSE(descriptor.isOpen());
}

TEST_CASE("FileDescriptor works through the IDataDescriptor interface", "[filedescriptor]") {
    TempFile file;
    {
        FileDescriptor concrete(file.path, FileDescriptorMode::Append);
        IDataDescriptor& descriptor = concrete;
        const char payload[] = "polymorphic";
        REQUIRE(descriptor.append(payload, sizeof(payload) - 1) == sizeof(payload) - 1);
    }

    REQUIRE(readFile(file.path) == "polymorphic");
}
