# ───────────────────────────────────────────────────────────────────────────── 
# Target: priority_queue_tests
# Alias: containers::priority_queue_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(priority_queue_tests)

# Target alias
add_executable(containers::priority_queue_tests
    ALIAS priority_queue_tests
)

# Target sources
target_sources(priority_queue_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/priority_queue_tests.cpp
)

# Target dependencies
target_link_libraries(priority_queue_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(priority_queue_tests
    DISCOVERY_MODE PRE_TEST
)
