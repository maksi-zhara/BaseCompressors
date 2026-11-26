# BaseCompressors

A collection of basic compressors (RLE, Huffman, and more) implemented in C++.

## Layout

```
include/basecompressors/            public headers
include/basecompressors/Compressors/  compressor interfaces (IDataCompressor, RLECompressor, HuffmanCompressor)
include/basecompressors/Descriptors/  data descriptors (IDataDescriptor, FileDescriptor, StringDescriptor)
include/basecompressors/Logger/       logging interfaces (ILogger, NoLogger, DebugLogger)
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

## CLI

```
basecompressors_cli <action> <method> <input> [output] [--logger <none|debug>]
```

- `action` — `compress` or `decompress`
- `method` — `rle` or `huffman`
- `input` — path to an existing file, otherwise treated as a literal string
- `output` — optional output file; if omitted, the result goes to stdout
- `--logger <none|debug>` — select the logger (default `none`)

Run `basecompressors_cli --help` for the full help. On a bad invocation the
error message and the help are printed to stderr and the exit code is non-zero.

The CLI picks the pieces based on the arguments:

- **input descriptor** — a `FileDescriptor` (read mode) if `input` is an existing
  file, otherwise a `StringDescriptor` holding the literal string;
- **output descriptor** — a `FileDescriptor` (append + write) if `output` is
  given (the file is truncated first), otherwise a `StringDescriptor` whose
  contents are written to stdout;
- **compressor** — `RLECompressor` or `HuffmanCompressor`;
- **logger** — `NoLogger` (`none`) or `DebugLogger` (`debug`), whose report is
  printed to stderr after the run.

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
