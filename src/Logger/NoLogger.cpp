#include "basecompressors/Logger/NoLogger.hpp"

#include <iostream>

namespace basecompressors {

void NoLogger::StartCompress(std::size_t /*inputSize*/) {
    // Nothing to collect.
}

void NoLogger::EndCompress(std::size_t /*outputSize*/) {
    // Nothing to collect.
}

void NoLogger::StartDecompress(std::size_t /*inputSize*/) {
    // Nothing to collect.
}

void NoLogger::EndDecompress(std::size_t /*outputSize*/) {
    // Nothing to collect.
}

void NoLogger::PrintLogResult() const {
    std::cerr << "NoLogger: no metrics were collected." << std::endl;
}

}  // namespace basecompressors
