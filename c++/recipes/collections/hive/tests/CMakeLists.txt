# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: hive_test
# Alias: collections::hive_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::hive_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hive_test)

# Target alias
add_executable(collections::hive_test
    ALIAS hive_test
)

# Target sources
target_sources(hive_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/hive_test.cpp
)

# Target dependencies
target_link_libraries(hive_test
    PRIVATE
        collections::hive_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hive_test
    DISCOVERY_MODE PRE_TEST
)
