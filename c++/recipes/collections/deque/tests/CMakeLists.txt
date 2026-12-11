# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: deque_test
# Alias: collections::deque_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::deque_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(deque_test)

# Target alias
add_executable(collections::deque_test
    ALIAS deque_test
)

# Target sources
target_sources(deque_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/deque_test.cpp
)

# Target dependencies
target_link_libraries(deque_test
    PRIVATE
        collections::deque_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(deque_test
    DISCOVERY_MODE PRE_TEST
)
