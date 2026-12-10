# BaseCompressors

A collection of basic compressors (RLE and Huffman) implemented in C++, with
pluggable loggers and I/O descriptors. Both compressors are fully implemented,
and the CLI can use either a silent logger or a debug logger.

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

## Compressors

Both `IDataCompressor` implementations live in `src/Compressors/` and are
available through the CLI (`method` argument) and the `Compress`/`Decompress`
API.

### RLE (`rle`)

Run-length encoding. The input is streamed straight from the descriptor and the
output is appended as it is produced — the whole payload never has to fit in
memory. The encoded format is a sequence of `(byte, count)` pairs, where each
count is a single byte in the range `1..255`; runs longer than 255 are split
into several pairs. An empty input produces an empty output.

### Huffman (`huffman`)

Canonical Huffman coding. The whole payload is read into memory so that symbol
frequencies can be counted, an optimal prefix code is built, and the message is
then emitted as a packed bit stream. The stream is self-describing: only the
per-symbol code lengths are stored, and both sides derive the same canonical
codes from them, so the tree itself is never serialised.

Compressed layout (all multi-byte values little-endian):

```
[0 .. 7]    original payload size, uint64
[8 .. 263]  code length of each of the 256 symbols (0 = symbol unused)
[264 .. ]   the encoded message, packed MSB-first into bytes
```

An empty input produces an empty output. Malformed input (a truncated header or
bit stream) raises `std::runtime_error`, which the CLI reports and turns into a
non-zero exit code.

> Note: the header is fixed at 264 bytes. This keeps the format simple, but for
> very small inputs the header outweighs the payload.

## Loggers

`ILogger` implementations live in `src/Logger/` and are selected with
`--logger`:

- **`NoLogger`** (`none`) — collects nothing; `PrintLogResult()` only prints a
  short notice.
- **`DebugLogger`** (`debug`) — times the run and reports the operation
  (`compress`/`decompress`), the input and output sizes, the elapsed time in
  microseconds and the output/input ratio. Each `Start.../End...` pair
  overwrites the previous metrics, so the report describes the most recent run.

Example report:

```
DebugLogger action=compress input=64B output=300B time=73us ratio=468.8%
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
