#pragma once

#include "basecompressors/Descriptors/IDataDescriptor.hpp"

#include <string>

namespace basecompressors {

/// IDataDescriptor backed by an in-memory std::string.
///
/// Handy for tests and for algorithms that need the whole payload in memory.
/// The descriptor is always "open"; close() is a no-op.
class StringDescriptor final : public IDataDescriptor {
public:
    StringDescriptor() = default;

    /// Starts with the given contents; the read cursor starts at the beginning.
    explicit StringDescriptor(std::string data);

    std::size_t read(char* out, std::size_t len) const override;
    std::size_t readAll(char* out) const override;
    std::size_t append(const char* data, std::size_t len) override;
    std::size_t write(const char* data, std::size_t len, std::size_t offsetFromStart) override;
    bool isOpen() const override;
    std::size_t size() const override;
    void close() override;

    /// Access to the stored data.
    [[nodiscard]] const std::string& GetStdString() const noexcept;

private:
    std::string data_;

    // Mutable so that the const read()/readAll() can advance the cursor.
    mutable std::size_t readPos_ = 0;
};

}  // namespace basecompressors
