#include "basecompressors/Compressors/RLECompressor.hpp"

#include <string>

void basecompressors::RLECompressor::Compress(const IDataDescriptor &inputDescriptor,
    IDataDescriptor &outputDescriptor, ILogger &logger) const {
    if (!inputDescriptor.isOpen()) return;

    logger.StartCompress(inputDescriptor.size());

    char prevByte = 0;
    if (inputDescriptor.read(&prevByte, 1) == 0) {
        logger.EndCompress(outputDescriptor.size());
        return;
    }

    unsigned char count = 1;
    char currentByte;
    while (inputDescriptor.read(&currentByte, 1) != 0) {
        if (currentByte == prevByte && count < 255) {
            count++;
        }
        else {
            outputDescriptor.append(&prevByte, 1);
            outputDescriptor.append(reinterpret_cast<const char *>(&count), 1);
            prevByte = currentByte;
            count = 1;
        }
    }
    outputDescriptor.append(&prevByte, 1);
    outputDescriptor.append(reinterpret_cast<const char *>(&count), 1);

    logger.EndCompress(outputDescriptor.size());
}

void basecompressors::RLECompressor::Decompress(const IDataDescriptor &inputDescriptor,
    IDataDescriptor &outputDescriptor, ILogger &logger) const {
    if (!inputDescriptor.isOpen()) return;

    logger.StartDecompress(inputDescriptor.size());

    char symbol = 0;
    unsigned char count = 0;
    while (inputDescriptor.read(&symbol, 1) != 0) {
        if (inputDescriptor.read(reinterpret_cast<char *>(&count), 1) == 0) {
            break;
        }
        std::string run(count, symbol);
        outputDescriptor.append(run.data(), run.size());
    }
    logger.EndDecompress(outputDescriptor.size());
}
