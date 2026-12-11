# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: inplace_vector_test
# Alias: collections::inplace_vector_test
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::inplace_vector_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(inplace_vector_test)

# Target alias
add_executable(collections::inplace_vector_test
    ALIAS inplace_vector_test
)

# Target sources
target_sources(inplace_vector_test
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/inplace_vector_test.cpp
)

# Target dependencies
target_link_libraries(inplace_vector_test
    PRIVATE
        collections::inplace_vector_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(inplace_vector_test
    DISCOVERY_MODE PRE_TEST
)
