#pragma once

#include <cstddef>

namespace basecompressors {

/// Abstract source/sink of bytes used by the compressors.
///
/// A single descriptor can act both as an input (read/readAll) and as an
/// output (append/write). This lets an encoder stream its result while it is
/// still working (e.g. RLE can append to a file as it encodes), while other
/// algorithms first need the complete message (e.g. Huffman).
class IDataDescriptor {
public:
    IDataDescriptor() = default;

    IDataDescriptor(const IDataDescriptor&) = delete;
    IDataDescriptor& operator=(const IDataDescriptor&) = delete;
    IDataDescriptor(IDataDescriptor&&) = delete;
    IDataDescriptor& operator=(IDataDescriptor&&) = delete;

    /// Virtual so that derived objects are destroyed correctly through a base
    /// pointer. Concrete descriptors release their resources by calling
    /// close() in their own destructor: calling the pure virtual close() from
    /// this base destructor would be undefined behaviour.
    virtual ~IDataDescriptor() = default;

    /// Reads up to `len` bytes from the current read position into `out`.
    ///
    /// Const because a compressor receives its input as
    /// `const IDataDescriptor&`; the read cursor is internal state that is
    /// allowed to change (implementations make it `mutable`).
    /// @return number of bytes actually read (0 once the end is reached or if
    ///         reading is not allowed by the descriptor).
    virtual std::size_t read(char* out, std::size_t len) const = 0;

    /// Reads all remaining bytes into `out`.
    /// The caller must ensure `out` can hold all the remaining data.
    /// @return number of bytes actually read (0 if reading is not allowed).
    virtual std::size_t readAll(char* out) const = 0;

    /// Appends `len` bytes from `data` at the end of the data.
    /// @return number of bytes written (0 if appending is not allowed).
    virtual std::size_t append(const char* data, std::size_t len) = 0;

    /// Writes `len` bytes from `data` at `offsetFromStart`, overwriting
    /// whatever is already there.
    /// @return number of bytes written (0 if writing is not allowed).
    virtual std::size_t write(const char* data, std::size_t len, std::size_t offsetFromStart) = 0;

    /// @return true while the descriptor is usable.
    virtual bool isOpen() const = 0;

    /// @return number of bytes left from the current read position to the end.
    virtual std::size_t size() const = 0;

    /// Releases the underlying resources. Must be safe to call more than once.
    virtual void close() = 0;
};

}  // namespace basecompressors
