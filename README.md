# BaseCompressors

A collection of basic compressors (RLE, Huffman, and more) implemented in C++.

## Layout

```
include/basecompressors/            public headers
include/basecompressors/Compressors/  compressor interfaces (IDataCompressor, RLECompressor)
include/basecompressors/Descriptors/  data descriptors (IDataDescriptor, FileDescriptor, StringDescriptor)
include/basecompressors/Logger/       logging interfaces (ILogger, NoLogger)
src/                                library sources + CLI entry point
src/Compressors/                    compressor implementations
src/Descriptors/                    descriptor implementations
src/Logger/                         logger implementations
tests/                              unit tests (Catch2)
```

## Building

```sh
cmake -S . -B build
cmake --build build
```

Run the CLI:

```sh
./build/bin/basecompressors_cli
```

## Testing

Tests are built by default. Run them with CTest:

```sh
ctest --test-dir build --output-on-failure
```

Or run the test binary directly:

```sh
./build/bin/basecompressors_tests
```

To skip tests during configuration:

```sh
cmake -S . -B build -DBASECOMPRESSORS_BUILD_TESTS=OFF
```

## Requirements

- CMake 3.24+
- A C++20 compiler
- Internet access on the first configure (Catch2 is fetched via `FetchContent`)
