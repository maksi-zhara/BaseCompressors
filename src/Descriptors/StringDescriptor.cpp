#include "basecompressors/Descriptors/StringDescriptor.hpp"

#include <algorithm>
#include <cstring>
#include <utility>

namespace basecompressors {

StringDescriptor::StringDescriptor(std::string data) : data_(std::move(data)) {}

std::size_t StringDescriptor::read(char* out, std::size_t len) const {
    if (out == nullptr || len == 0 || readPos_ >= data_.size()) {
        return 0;
    }

    const auto count = std::min(len, data_.size() - readPos_);
    std::memcpy(out, data_.data() + readPos_, count);
    readPos_ += count;
    return count;
}

std::size_t StringDescriptor::readAll(char* out) const {
    if (out == nullptr || readPos_ >= data_.size()) {
        return 0;
    }

    const auto count = data_.size() - readPos_;
    std::memcpy(out, data_.data() + readPos_, count);
    readPos_ += count;
    return count;
}

std::size_t StringDescriptor::append(const char* data, std::size_t len) {
    if (data == nullptr || len == 0) {
        return 0;
    }

    data_.append(data, len);
    return len;
}

std::size_t StringDescriptor::write(const char* data, std::size_t len, std::size_t offsetFromStart) {
    if (data == nullptr || len == 0) {
        return 0;
    }

    if (data_.size() < offsetFromStart + len) {
        data_.resize(offsetFromStart + len, '\0');
    }
    std::memcpy(data_.data() + offsetFromStart, data, len);
    return len;
}

bool StringDescriptor::isOpen() const {
    return true;
}

std::size_t StringDescriptor::size() const {
    if (readPos_ >= data_.size()) {
        return 0;
    }
    return data_.size() - readPos_;
}

void StringDescriptor::close() {
    // Nothing to release: the data lives in memory.
}

const std::string& StringDescriptor::GetStdString() const noexcept {
    return data_;
}

}  // namespace basecompressors
