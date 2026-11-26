#include "basecompressors/Descriptors/FileDescriptor.hpp"

#include <stdexcept>
#include <utility>

namespace basecompressors {

namespace {

std::streamsize toStreamsize(std::size_t value) {
    return static_cast<std::streamsize>(value);
}

/// Translates the mode flags into an std::fstream open mode.
std::ios::openmode toOpenMode(FileDescriptorMode mode) {
    std::ios::openmode result = std::ios::binary;

    if (hasFlag(mode, FileDescriptorMode::Read)) {
        result |= std::ios::in;
    }

    if (hasFlag(mode, FileDescriptorMode::Append)) {
        result |= std::ios::out | std::ios::app;
    } else if (hasFlag(mode, FileDescriptorMode::Write)) {
        result |= std::ios::out;
    }

    return result;
}

}  // namespace

FileDescriptor::FileDescriptor(std::filesystem::path path, FileDescriptorMode mode)
    : path_(std::move(path)), mode_(mode) {
    if (!std::filesystem::exists(path_)) {
        // Touch the file so it can be opened for reading and writing.
        std::ofstream create(path_, std::ios::binary);
    }

    stream_.open(path_, toOpenMode(mode_));
    if (!stream_.is_open()) {
        throw std::runtime_error("FileDescriptor: failed to open '" + path_.string() + "'");
    }
}

FileDescriptor::~FileDescriptor() {
    close();
}

std::size_t FileDescriptor::read(char* out, std::size_t len) const {
    if (!isOpen() || !allows(FileDescriptorMode::Read) || out == nullptr || len == 0) {
        return 0;
    }

    stream_.clear();
    stream_.flush();  // make sure earlier writes are visible to the read
    stream_.seekg(readPos_);
    stream_.read(out, toStreamsize(len));

    const auto read = static_cast<std::size_t>(stream_.gcount());
    readPos_ += static_cast<std::streamoff>(read);
    return read;
}

std::size_t FileDescriptor::readAll(char* out) const {
    if (!isOpen() || !allows(FileDescriptorMode::Read) || out == nullptr) {
        return 0;
    }

    stream_.clear();
    stream_.flush();
    stream_.seekg(0, std::ios::end);
    const std::streamoff end = stream_.tellg();
    if (end < 0 || end <= readPos_) {
        return 0;
    }

    const auto remaining = static_cast<std::size_t>(end - readPos_);
    stream_.clear();
    stream_.seekg(readPos_);
    stream_.read(out, toStreamsize(remaining));

    const auto read = static_cast<std::size_t>(stream_.gcount());
    readPos_ += static_cast<std::streamoff>(read);
    return read;
}

std::size_t FileDescriptor::append(const char* data, std::size_t len) {
    if (!isOpen() || !allows(FileDescriptorMode::Append) || data == nullptr || len == 0) {
        return 0;
    }

    stream_.clear();
    stream_.seekp(0, std::ios::end);
    stream_.write(data, toStreamsize(len));
    if (!stream_) {
        stream_.clear();
        return 0;
    }
    return len;
}

std::size_t FileDescriptor::write(const char* data, std::size_t len, std::size_t offsetFromStart) {
    if (!isOpen() || !allows(FileDescriptorMode::Write) || data == nullptr || len == 0) {
        return 0;
    }

    stream_.clear();
    stream_.seekp(static_cast<std::streamoff>(offsetFromStart));
    stream_.write(data, toStreamsize(len));
    if (!stream_) {
        stream_.clear();
        return 0;
    }
    return len;
}

bool FileDescriptor::isOpen() const {
    return stream_.is_open();
}

std::size_t FileDescriptor::size() const {
    if (!stream_.is_open()) {
        return 0;
    }

    stream_.flush();  // make sure buffered writes are on disk
    std::error_code error;
    const auto bytes = std::filesystem::file_size(path_, error);
    if (error) {
        return 0;
    }

    const auto total = static_cast<std::streamoff>(bytes);
    if (readPos_ >= total) {
        return 0;
    }
    return static_cast<std::size_t>(total - readPos_);
}

void FileDescriptor::close() {
    if (stream_.is_open()) {
        stream_.flush();
        stream_.close();
    }
}

const std::filesystem::path& FileDescriptor::path() const noexcept {
    return path_;
}

FileDescriptorMode FileDescriptor::mode() const noexcept {
    return mode_;
}

bool FileDescriptor::allows(FileDescriptorMode flag) const noexcept {
    return hasFlag(mode_, flag);
}

}  // namespace basecompressors
