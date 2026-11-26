include(FetchContent)

FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.16.1
    GIT_SHALLOW    TRUE
)

# Keep Catch2's own build and install footprint minimal.
set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
set(CATCH_INSTALL_EXTRAS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(Catch2)

add_executable(basecompressors_tests
    test_basecompressors.cpp
    test_filedescriptor.cpp
    test_stringdescriptor.cpp
        unit/Compressors/test_rlecompressor.cpp
        unit/Compressors/test_huffmancompressor.cpp
)

target_link_libraries(basecompressors_tests
    PRIVATE
        basecompressors
        Catch2::Catch2WithMain
)

# Register the tests with CTest.
list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(basecompressors_tests)
