# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: btree_test
# Alias: collections::btree_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(btree_test)

# Target alias
add_executable(collections::btree_test
    ALIAS btree_test
)

# Target sources
target_sources(btree_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/btree_test.cpp
)

# Target dependencies
target_link_libraries(btree_test
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(btree_test
    DISCOVERY_MODE PRE_TEST
)
