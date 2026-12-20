# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: collections_test
# Alias: collections::collections_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::collections_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(collections_test)

# Target alias
add_executable(collections::collections_test
    ALIAS collections_test
)

# Target sources
target_sources(collections_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/collections_test.cpp
)

# Target dependencies
target_link_libraries(collections_test
    PRIVATE
        collections::collections_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(collections_test
    DISCOVERY_MODE PRE_TEST
)
