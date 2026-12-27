# ───────────────────────────────────────────────────────────────────────────── 
# Target: vector_tests
# Alias: containers::vector_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(vector_tests)

# Target alias
add_executable(containers::vector_tests ALIAS vector_tests)

# Target sources
target_sources(vector_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vector_tests.cpp
)

# Target dependencies
target_link_libraries(vector_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(vector_tests
    DISCOVERY_MODE PRE_TEST
)
