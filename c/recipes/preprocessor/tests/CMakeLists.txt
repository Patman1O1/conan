# ── Settings ─────────────────────────────────────────────────────────────────
enable_language(CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: preprocessor_test
# Alias: preprocessor::preprocessor_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               preprocessor::preprocessor_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(preprocessor_test)

# Target alias
add_executable(preprocessor::preprocessor_test
    ALIAS preprocessor_test
)

# Target sources
target_sources(preprocessor_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/preprocessor_test.cpp
)

# Target dependencies
target_link_libraries(preprocessor_test
    PRIVATE
        preprocessor::preprocessor_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(preprocessor_test
    DISCOVERY_MODE PRE_TEST
)
