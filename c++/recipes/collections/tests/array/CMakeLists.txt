# ───────────────────────────────────────────────────────────────────────────── 
# Target: array_tests
# Alias: collections::array_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(array_tests)

# Target alias
add_executable(collections::array_tests ALIAS array_tests)

# Target sources
target_sources(array_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/array_tests.cpp
)

# Target dependencies
target_link_libraries(array_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(array_tests
    DISCOVERY_MODE PRE_TEST
)
