# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: htable_test
# Alias: collections::htable_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::htable_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(htable_test)

# Target alias
add_executable(collections::htable_test
    ALIAS htable_test
)

# Target sources
target_sources(htable_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/htable_test.cpp
)

# Target dependencies
target_link_libraries(htable_test
    PRIVATE
        collections::htable_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(htable_test
    DISCOVERY_MODE PRE_TEST
)
