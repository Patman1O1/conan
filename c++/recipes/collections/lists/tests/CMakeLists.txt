# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: lists_test
# Alias: collections::lists_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::lists_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(lists_test)

# Target alias
add_executable(collections::lists_test
    ALIAS lists_test
)

# Target sources
target_sources(lists_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/lists_test.cpp
)

# Target dependencies
target_link_libraries(lists_test
    PRIVATE
        collections::lists_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(lists_test
    DISCOVERY_MODE PRE_TEST
)
