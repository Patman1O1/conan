# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: rbtree_test
# Alias: collections::rbtree_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::rbtree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(rbtree_test)

# Target alias
add_executable(collections::rbtree_test
    ALIAS rbtree_test
)

# Target sources
target_sources(rbtree_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/rbtree_test.cpp
)

# Target dependencies
target_link_libraries(rbtree_test
    PRIVATE
        collections::rbtree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(rbtree_test
    DISCOVERY_MODE PRE_TEST
)
