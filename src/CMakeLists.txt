# Core library with the compressor implementations.
# Add new compressor sources here as they are implemented (e.g. RLE.cpp, Huffman.cpp).
add_library(basecompressors STATIC
    basecompressors.cpp
    Descriptors/FileDescriptor.cpp
    Descriptors/StringDescriptor.cpp
        Compressors/RLECompressor.cpp
        Logger/NoLogger.cpp
        Logger/DebugLogger.cpp
        Compressors/HuffmanCompressor.cpp
)

target_include_directories(basecompressors
    PUBLIC ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(basecompressors PUBLIC cxx_std_20)

target_compile_definitions(basecompressors
    PRIVATE BASECOMPRESSORS_VERSION="${PROJECT_VERSION}"
)

# Command-line entry point.
add_executable(basecompressors_cli main.cpp)
target_link_libraries(basecompressors_cli PRIVATE basecompressors)
