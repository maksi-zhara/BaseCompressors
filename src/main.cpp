#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

#include "basecompressors/Compressors/HuffmanCompressor.hpp"
#include "basecompressors/Compressors/IDataCompressor.hpp"
#include "basecompressors/Compressors/RLECompressor.hpp"
#include "basecompressors/Descriptors/FileDescriptor.hpp"
#include "basecompressors/Descriptors/IDataDescriptor.hpp"
#include "basecompressors/Descriptors/StringDescriptor.hpp"
#include "basecompressors/Logger/DebugLogger.hpp"
#include "basecompressors/Logger/ILogger.hpp"
#include "basecompressors/Logger/NoLogger.hpp"

namespace {

using basecompressors::DebugLogger;
using basecompressors::FileDescriptor;
using basecompressors::FileDescriptorMode;
using basecompressors::HuffmanCompressor;
using basecompressors::IDataCompressor;
using basecompressors::IDataDescriptor;
using basecompressors::ILogger;
using basecompressors::NoLogger;
using basecompressors::RLECompressor;
using basecompressors::StringDescriptor;

constexpr const char* kProgramName = "basecompressors_cli";

struct Options {
    std::string action;                  // "compress" | "decompress"
    std::string method;                  // "rle" | "huffman"
    std::string input;                   // file path or literal string
    std::optional<std::string> output;   // output path, if provided
    std::string logger = "none";         // "none" | "debug"
};

void PrintHelp(std::ostream& out) {
    out << "BaseCompressors CLI\n\n"
        << "Usage:\n"
        << "  " << kProgramName
        << " <action> <method> <input> [output] [--logger <none|debug>]\n\n"
        << "Arguments:\n"
        << "  action    what to do: compress | decompress\n"
        << "  method    which algorithm: rle | huffman\n"
        << "  input     path to an existing file, otherwise treated as a literal\n"
        << "            string to use directly\n"
        << "  output    optional path to write the result to; if omitted, the\n"
        << "            result is written to standard output\n\n"
        << "Options:\n"
        << "  --logger <none|debug>  select the logger (default: none)\n"
        << "  -h, --help             show this help and exit\n\n"
        << "Examples:\n"
        << "  " << kProgramName << " compress rle \"AAAAAAA\"\n"
        << "  " << kProgramName << " compress huffman input.bin out.bin --logger debug\n"
        << "  " << kProgramName << " decompress rle encoded.bin\n";
}

bool IsValidAction(const std::string& action) {
    return action == "compress" || action == "decompress";
}

bool IsValidMethod(const std::string& method) {
    return method == "rle" || method == "huffman";
}

bool IsValidLogger(const std::string& logger) {
    return logger == "none" || logger == "debug";
}

struct ParseResult {
    std::optional<Options> options;
    std::string error;
    bool helpRequested = false;
};

ParseResult Parse(int argc, char** argv) {
    ParseResult result;
    Options options;
    std::vector<std::string> positional;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "-h" || arg == "--help") {
            result.helpRequested = true;
            return result;
        }

        if (arg == "--logger" || arg.rfind("--logger=", 0) == 0) {
            std::string value;
            if (arg == "--logger") {
                if (i + 1 >= argc) {
                    result.error = "option '--logger' requires a value (none|debug)";
                    return result;
                }
                value = argv[++i];
            } else {
                value = arg.substr(std::string("--logger=").size());
            }

            if (!IsValidLogger(value)) {
                result.error = "unknown logger '" + value + "' (expected none|debug)";
                return result;
            }
            options.logger = value;
            continue;
        }

        if (arg.size() > 1 && arg[0] == '-') {
            result.error = "unknown option '" + arg + "'";
            return result;
        }

        positional.push_back(arg);
    }

    if (positional.size() < 3) {
        result.error = "missing required arguments: <action> <method> <input>";
        return result;
    }
    if (positional.size() > 4) {
        result.error = "too many arguments";
        return result;
    }

    options.action = positional[0];
    options.method = positional[1];
    options.input = positional[2];
    if (positional.size() == 4) {
        options.output = positional[3];
    }

    if (!IsValidAction(options.action)) {
        result.error = "unknown action '" + options.action + "' (expected compress|decompress)";
        return result;
    }
    if (!IsValidMethod(options.method)) {
        result.error = "unknown method '" + options.method + "' (expected rle|huffman)";
        return result;
    }

    result.options = std::move(options);
    return result;
}

// True if `input` points at an existing regular file.
bool IsExistingFile(const std::string& input) {
    std::error_code error;
    return std::filesystem::is_regular_file(input, error);
}

IDataCompressor& SelectCompressor(const std::string& method) {
    if (method == "rle") {
        return RLECompressor::GetInstance<RLECompressor>();
    }
    return HuffmanCompressor::GetInstance<HuffmanCompressor>();
}

ILogger& SelectLogger(const std::string& logger) {
    if (logger == "debug") {
        return DebugLogger::GetInstance<DebugLogger>();
    }
    return NoLogger::GetInstance<NoLogger>();
}

void Run(IDataCompressor& compressor, const std::string& action, const IDataDescriptor& input,
         IDataDescriptor& output, ILogger& logger) {
    if (action == "compress") {
        compressor.Compress(input, output, logger);
    } else {
        compressor.Decompress(input, output, logger);
    }
}

// Opens (truncating) the file at `path` for streaming output.
FileDescriptor OpenOutputFile(const std::string& path) {
    std::error_code error;
    std::filesystem::remove(path, error);  // start from an empty file
    return FileDescriptor(path, FileDescriptorMode::Append | FileDescriptorMode::Write);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc <= 1) {
        PrintHelp(std::cout);
        return 0;
    }

    const ParseResult parsed = Parse(argc, argv);

    if (parsed.helpRequested) {
        PrintHelp(std::cout);
        return 0;
    }

    if (!parsed.options) {
        std::cerr << "Error: " << parsed.error << "\n\n";
        PrintHelp(std::cerr);
        return 1;
    }

    const Options& options = *parsed.options;
    IDataCompressor& compressor = SelectCompressor(options.method);
    ILogger& logger = SelectLogger(options.logger);

    // Runs the operation on `input`; the output goes to a file if one was given,
    // otherwise to standard output.
    const auto runWithInput = [&](const IDataDescriptor& input) {
        if (options.output) {
            FileDescriptor output = OpenOutputFile(*options.output);
            Run(compressor, options.action, input, output, logger);
        } else {
            StringDescriptor output;
            Run(compressor, options.action, input, output, logger);
            const std::string& result = output.GetStdString();
            std::cout.write(result.data(), static_cast<std::streamsize>(result.size()));
        }
    };

    try {
        // Open the input first, so that using the same path for input and output
        // does not destroy the input file before it is read.
        if (IsExistingFile(options.input)) {
            FileDescriptor input(options.input, FileDescriptorMode::Read);
            runWithInput(input);
        } else {
            StringDescriptor input(options.input);
            runWithInput(input);
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }

    logger.PrintLogResult();
    return 0;
}
