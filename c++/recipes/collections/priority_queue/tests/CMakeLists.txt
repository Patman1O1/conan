# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: priority_queue_test
# Alias: collections::priority_queue_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::priority_queue_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(priority_queue_test)

# Target alias
add_executable(collections::priority_queue_test
    ALIAS priority_queue_test
)

# Target sources
target_sources(priority_queue_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/priority_queue_test.cpp
)

# Target dependencies
target_link_libraries(priority_queue_test
    PRIVATE
        collections::priority_queue_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(priority_queue_test
    DISCOVERY_MODE PRE_TEST
)
