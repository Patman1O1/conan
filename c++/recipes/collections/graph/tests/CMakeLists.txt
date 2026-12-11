# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: graph_test
# Alias: collections::graph_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::graph_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(graph_test)

# Target alias
add_executable(collections::graph_test
    ALIAS graph_test
)

# Target sources
target_sources(graph_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/graph_test.cpp
)

# Target dependencies
target_link_libraries(graph_test
    PRIVATE
        collections::graph_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(graph_test
    DISCOVERY_MODE PRE_TEST
)
