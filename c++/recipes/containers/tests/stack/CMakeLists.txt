# ───────────────────────────────────────────────────────────────────────────── 
# Target: stack_tests
# Alias: containers::stack_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(stack_tests)

# Target alias
add_executable(containers::stack_tests
    ALIAS stack_tests
)

# Target sources
target_sources(stack_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/stack_tests.cpp
)

# Target dependencies
target_link_libraries(stack_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(stack_tests
    DISCOVERY_MODE PRE_TEST
)
