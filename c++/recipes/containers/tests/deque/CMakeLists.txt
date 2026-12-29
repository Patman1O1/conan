# ─────────────────────────────────────────────────────────────────────────────
# Target: deque_tests
# Alias: containers::deque_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(deque_tests)

# Target alias
add_executable(containers::deque_tests
    ALIAS deque_tests
)

# Target sources
target_sources(deque_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/deque_tests.cpp
)

# Target dependencies
target_link_libraries(deque_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(deque_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: deque_iterator_tests
# Alias: containers::deque::iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(deque_iterator_tests)

# Target alias
add_executable(containers::deque::iterator_tests
    ALIAS deque_iterator_tests
)

# Target sources
target_sources(deque_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(deque_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(deque_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
