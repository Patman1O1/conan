# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: hashing_test
# Alias: collections::hashing_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::hashing_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hashing_test)

# Target alias
add_executable(collections::hashing_test
    ALIAS hashing_test
)

# Target sources
target_sources(hashing_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/hashing_test.cpp
)

# Target dependencies
target_link_libraries(hashing_test
    PRIVATE
        collections::hashing_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hashing_test
    DISCOVERY_MODE PRE_TEST
)
