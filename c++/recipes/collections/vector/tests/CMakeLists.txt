# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: vector_tests
# Alias: collections::vector_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::vector_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(vector_tests)

# Target alias
add_executable(collections::vector_tests
    ALIAS vector_tests
)

# Target sources
target_sources(vector_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vector_tests.cpp
)

# Target dependencies
target_link_libraries(vector_tests
    PRIVATE
        collections::vector_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(vector_tests
    DISCOVERY_MODE PRE_TEST
)
