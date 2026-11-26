#pragma once
#include "basecompressors/Compressors/IDataCompressor.hpp"
namespace basecompressors {
    class RLECompressor : public IDataCompressor {
    public:
        // The default argument is repeated here (defaults are not inherited),
        // so that calling Compress/Decompress on an RLECompressor with two
        // arguments still picks up the NoLogger default.
        void Compress(const IDataDescriptor &inputDescriptor, IDataDescriptor &outputDescriptor,
                      ILogger &logger = NoLogger::GetInstance<NoLogger>()) const override;
        void Decompress(const IDataDescriptor &inputDescriptor, IDataDescriptor &outputDescriptor,
                        ILogger &logger = NoLogger::GetInstance<NoLogger>()) const override;
    };
}
