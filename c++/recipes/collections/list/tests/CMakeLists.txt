# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: list_test
# Alias: collections::list_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::list_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_test)

# Target alias
add_executable(collections::list_test
    ALIAS list_test
)

# Target sources
target_sources(list_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/list_test.cpp
)

# Target dependencies
target_link_libraries(list_test
    PRIVATE
        collections::list_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(list_test
    DISCOVERY_MODE PRE_TEST
)
