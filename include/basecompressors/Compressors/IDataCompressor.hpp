#pragma once

#include "basecompressors/Descriptors/IDataDescriptor.hpp"
#include "basecompressors/Logger/NoLogger.hpp"

#include <type_traits>

namespace basecompressors {

/// Interface for the compressors/archivers (RLE, Huffman, ...).
///
/// Implementations are stateless singletons and are obtained through
/// GetInstance<T>(). Compress/Decompress are const and take their input as a
/// `const IDataDescriptor&` (reading from a descriptor is a const operation).
class IDataCompressor {
public:
    IDataCompressor() = default;

    IDataCompressor(const IDataCompressor&) = delete;
    IDataCompressor& operator=(const IDataCompressor&) = delete;
    IDataCompressor(IDataCompressor&&) = delete;
    IDataCompressor& operator=(IDataCompressor&&) = delete;

    virtual ~IDataCompressor() = default;

    /// Reads the whole payload from `inputDescriptor` and writes the compressed
    /// result to `outputDescriptor`, reporting metrics to `logger`.
    virtual void Compress(const IDataDescriptor& inputDescriptor,
                          IDataDescriptor& outputDescriptor,
                          ILogger& logger = NoLogger::GetInstance<NoLogger>()) const = 0;

    /// Reads the compressed payload from `inputDescriptor` and writes the
    /// decompressed result to `outputDescriptor`, reporting metrics to `logger`.
    virtual void Decompress(const IDataDescriptor& inputDescriptor,
                            IDataDescriptor& outputDescriptor,
                            ILogger& logger = NoLogger::GetInstance<NoLogger>()) const = 0;

    /// Returns the process-wide singleton instance of the compressor `T`.
    ///
    /// `T` must derive from IDataCompressor and be default-constructible. If
    /// `T` keeps its constructor private, it must also declare
    /// `friend class IDataCompressor;`.
    template <class T>
    static T& GetInstance() {
        static_assert(std::is_base_of_v<IDataCompressor, T>,
                      "T must derive from IDataCompressor");
        static T instance;
        return instance;
    }
};

}  // namespace basecompressors
