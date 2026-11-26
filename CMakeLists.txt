cmake_minimum_required(VERSION 3.24)

project(BaseCompressors
    VERSION 0.1.0
    DESCRIPTION "A collection of basic compressors (RLE, Huffman, ...) written in C++"
    LANGUAGES CXX)

# ---- Global settings --------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep all build artifacts in predictable locations.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Generate compile_commands.json for clangd and other tooling.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- Options ----------------------------------------------------------------
option(BASECOMPRESSORS_BUILD_TESTS "Build the unit tests" ON)

# ---- Sources ----------------------------------------------------------------
add_subdirectory(src)

# ---- Tests ------------------------------------------------------------------
if(BASECOMPRESSORS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
