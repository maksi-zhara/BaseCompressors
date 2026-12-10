#pragma once

#include "basecompressors/Logger/ILogger.hpp"

#include <chrono>
#include <cstddef>

namespace basecompressors {

/// Logger that times a single compress/decompress run and keeps its metrics.
///
/// Each Start.../End... pair records the operation, the input and output sizes
/// and the wall-clock duration; PrintLogResult() reports them on stderr. Since
/// the logger is a process-wide singleton, a later run simply overwrites the
/// metrics of the previous one.
class DebugLogger final : public ILogger {
public:
    void StartCompress(std::size_t inputSize) override;
    void EndCompress(std::size_t outputSize) override;
    void StartDecompress(std::size_t inputSize) override;
    void EndDecompress(std::size_t outputSize) override;
    void PrintLogResult() const override;

private:
    enum class Operation { None, Compress, Decompress };

    void Start(Operation operation, std::size_t inputSize);
    void End(std::size_t outputSize);

    Operation operation_ = Operation::None;
    std::size_t inputSize_ = 0;
    std::size_t outputSize_ = 0;
    bool finished_ = false;
    std::chrono::steady_clock::time_point start_{};
    std::chrono::steady_clock::duration elapsed_{};
};

}  // namespace basecompressors
