# ─────────────────────────────────────────────────────────────────────────────
# Target: queue_tests
# Alias: containers::queue_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(queue_tests)

# Target alias
add_executable(containers::queue_tests
    ALIAS queue_tests
)

# Target sources
target_sources(queue_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/queue_tests.cpp
)

# Target dependencies
target_link_libraries(queue_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(queue_tests
    DISCOVERY_MODE PRE_TEST
)
