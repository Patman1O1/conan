# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: circular_array_tests
# Alias: collections::circular_array_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::circular_array_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_array_tests)

# Target alias
add_executable(collections::circular_array_tests
    ALIAS circular_array_tests
)

# Target sources
target_sources(circular_array_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/circular_array_tests.cpp
)

# Target dependencies
target_link_libraries(circular_array_tests
    PRIVATE
        collections::circular_array_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_array_tests
    DISCOVERY_MODE PRE_TEST
)
