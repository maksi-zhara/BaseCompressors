#include "basecompressors/Logger/DebugLogger.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace basecompressors {

void DebugLogger::StartCompress(std::size_t inputSize) {
    Start(Operation::Compress, inputSize);
}

void DebugLogger::EndCompress(std::size_t outputSize) {
    End(outputSize);
}

void DebugLogger::StartDecompress(std::size_t inputSize) {
    Start(Operation::Decompress, inputSize);
}

void DebugLogger::EndDecompress(std::size_t outputSize) {
    End(outputSize);
}

void DebugLogger::Start(Operation operation, std::size_t inputSize) {
    operation_ = operation;
    inputSize_ = inputSize;
    outputSize_ = 0;
    finished_ = false;
    start_ = std::chrono::steady_clock::now();
}

void DebugLogger::End(std::size_t outputSize) {
    elapsed_ = std::chrono::steady_clock::now() - start_;
    outputSize_ = outputSize;
    finished_ = true;
}

void DebugLogger::PrintLogResult() const {
    if (operation_ == Operation::None) {
        std::cerr << "DebugLogger: no metrics were collected." << std::endl;
        return;
    }

    const char* const action = operation_ == Operation::Compress ? "compress" : "decompress";

    std::ostringstream line;
    line << "DebugLogger"
         << " action=" << action
         << " input=" << inputSize_ << "B"
         << " output=" << outputSize_ << "B";

    if (finished_) {
        const auto micros = std::chrono::duration_cast<std::chrono::microseconds>(elapsed_).count();
        line << " time=" << micros << "us";
        if (inputSize_ != 0) {
            const double ratio = 100.0 * static_cast<double>(outputSize_) / static_cast<double>(inputSize_);
            line << " ratio=" << std::fixed << std::setprecision(1) << ratio << "%";
        }
    } else {
        line << " (" << action << " did not finish)";
    }

    std::cerr << line.str() << std::endl;
}

}  // namespace basecompressors
