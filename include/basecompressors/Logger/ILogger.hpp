#pragma once

#include <cstddef>
#include <type_traits>

namespace basecompressors {

/// Collects metrics about a compression/decompression run.
///
/// A compressor brackets its work with StartCompress()/EndCompress() (or the
/// Decompress pair), passing the relevant sizes. The logger measures the
/// elapsed time itself and keeps everything it needs in its own state;
/// PrintLogResult() reports the collected metrics.
///
/// Loggers are stateless singletons obtained through GetInstance<T>().
class ILogger {
public:
    ILogger() = default;

    ILogger(const ILogger&) = delete;
    ILogger& operator=(const ILogger&) = delete;
    ILogger(ILogger&&) = delete;
    ILogger& operator=(ILogger&&) = delete;

    virtual ~ILogger() = default;

    /// Starts timing a compression whose input is `inputSize` bytes.
    virtual void StartCompress(std::size_t inputSize) = 0;

    /// Finishes the compression; `outputSize` is the size of the produced data.
    virtual void EndCompress(std::size_t outputSize) = 0;

    /// Starts timing a decompression whose input is `inputSize` bytes.
    virtual void StartDecompress(std::size_t inputSize) = 0;

    /// Finishes the decompression; `outputSize` is the size of the produced data.
    virtual void EndDecompress(std::size_t outputSize) = 0;

    /// Reports the collected metrics.
    virtual void PrintLogResult() const = 0;

    /// Returns the process-wide singleton instance of the logger `T`.
    ///
    /// `T` must derive from ILogger and be default-constructible. If `T` keeps
    /// its constructor private, it must also declare
    /// `friend class ILogger;`.
    template <class T>
    static T& GetInstance() {
        static_assert(std::is_base_of_v<ILogger, T>, "T must derive from ILogger");
        static T instance;
        return instance;
    }
};

}  // namespace basecompressors
