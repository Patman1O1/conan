# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: forward_list_test
# Alias: collections::forward_list_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::forward_list_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(forward_list_test)

# Target alias
add_executable(collections::forward_list_test
    ALIAS forward_list_test
)

# Target sources
target_sources(forward_list_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/forward_list_test.cpp
)

# Target dependencies
target_link_libraries(forward_list_test
    PRIVATE
        collections::forward_list_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(forward_list_test
    DISCOVERY_MODE PRE_TEST
)
