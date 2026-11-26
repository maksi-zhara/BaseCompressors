#pragma once

#include "basecompressors/Descriptors/IDataDescriptor.hpp"

#include <filesystem>
#include <fstream>

namespace basecompressors {

/// Flags describing what a FileDescriptor is allowed to do.
///
/// Values are bit flags and can be combined with operator|, e.g.
/// `FileDescriptorMode::Read | FileDescriptorMode::Append`.
enum class FileDescriptorMode : unsigned {
    Read      = 1u << 0,                ///< may read.
    Write     = 1u << 1,                ///< may write at an offset.
    Append    = 1u << 2,                ///< may append at the end.
    ReadWrite = (1u << 0) | (1u << 1),  ///< read + write.
};

/// Combines two modes into one flag set.
constexpr FileDescriptorMode operator|(FileDescriptorMode lhs, FileDescriptorMode rhs) noexcept {
    return static_cast<FileDescriptorMode>(static_cast<unsigned>(lhs) | static_cast<unsigned>(rhs));
}

/// @return true if `flag` is set in `value`.
constexpr bool hasFlag(FileDescriptorMode value, FileDescriptorMode flag) noexcept {
    return (static_cast<unsigned>(value) & static_cast<unsigned>(flag)) != 0u;
}

/// IDataDescriptor backed by a file on disk (std::fstream).
///
/// The file is created if it does not exist. Reads advance an internal read
/// cursor; writes never move that cursor. Operations that are not permitted by
/// the mode are ignored (they return 0).
class FileDescriptor final : public IDataDescriptor {
public:
    /// Opens (and creates, if needed) the file at `path`.
    /// @param mode which operations are allowed; also selects the fstream mode.
    /// @throws std::runtime_error if the file cannot be opened.
    FileDescriptor(std::filesystem::path path, FileDescriptorMode mode);

    /// Closes the file if it is still open.
    ~FileDescriptor() override;

    std::size_t read(char* out, std::size_t len) const override;
    std::size_t readAll(char* out) const override;
    std::size_t append(const char* data, std::size_t len) override;
    std::size_t write(const char* data, std::size_t len, std::size_t offsetFromStart) override;
    bool isOpen() const override;
    std::size_t size() const override;
    void close() override;

    /// Path this descriptor was created with.
    [[nodiscard]] const std::filesystem::path& path() const noexcept;

    /// Mode this descriptor was created with.
    [[nodiscard]] FileDescriptorMode mode() const noexcept;

private:
    [[nodiscard]] bool allows(FileDescriptorMode flag) const noexcept;

    std::filesystem::path path_;
    FileDescriptorMode mode_;

    // Mutable so that the const read()/readAll()/isOpen() can use the stream
    // and advance the read cursor.
    mutable std::fstream stream_;
    mutable std::streamoff readPos_ = 0;
};

}  // namespace basecompressors
