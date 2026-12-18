# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: trees_test
# Alias: collections::trees_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::trees_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(trees_test)

# Target alias
add_executable(collections::trees_test
    ALIAS trees_test
)

# Target sources
target_sources(trees_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/trees_test.cpp
)

# Target dependencies
target_link_libraries(trees_test
    PRIVATE
        collections::trees_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(trees_test
    DISCOVERY_MODE PRE_TEST
)
