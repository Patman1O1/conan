# ───────────────────────────────────────────────────────────────────────────── 
# Target: forward_list_tests
# Alias: collections::forward_list_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(forward_list_tests)

# Target alias
add_executable(collections::forward_list_tests ALIAS forward_list_tests)

# Target sources
target_sources(forward_list_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/forward_list_tests.cpp
)

# Target dependencies
target_link_libraries(forward_list_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(forward_list_tests
    DISCOVERY_MODE PRE_TEST
)
