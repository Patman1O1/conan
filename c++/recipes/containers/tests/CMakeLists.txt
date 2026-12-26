# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: containers_test
# Alias: containers::containers_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               containers::containers_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(containers_test)

# Target alias
add_executable(containers::containers_test
    ALIAS containers_test
)

# Target sources
target_sources(containers_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/containers_test.cpp
)

# Target dependencies
target_link_libraries(containers_test
    PRIVATE
        containers::containers_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(containers_test
    DISCOVERY_MODE PRE_TEST
)
