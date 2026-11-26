#pragma once

#include "basecompressors/Logger/ILogger.hpp"

namespace basecompressors {

/// Logger that collects nothing.
///
/// Used as the default logger by the compressors. All the metric hooks are
/// empty and PrintLogResult() reports that no metrics were collected.
class NoLogger final : public ILogger {
public:
    void StartCompress(std::size_t inputSize) override;
    void EndCompress(std::size_t outputSize) override;
    void StartDecompress(std::size_t inputSize) override;
    void EndDecompress(std::size_t outputSize) override;
    void PrintLogResult() const override;
};

}  // namespace basecompressors
