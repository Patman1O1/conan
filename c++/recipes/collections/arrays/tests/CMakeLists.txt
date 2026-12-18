# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: arrays_test
# Alias: collections::arrays_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::arrays_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(arrays_test)

# Target alias
add_executable(collections::arrays_test
    ALIAS arrays_test
)

# Target sources
target_sources(arrays_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/arrays_test.cpp
)

# Target dependencies
target_link_libraries(arrays_test
    PRIVATE
        collections::arrays_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(arrays_test
    DISCOVERY_MODE PRE_TEST
)
