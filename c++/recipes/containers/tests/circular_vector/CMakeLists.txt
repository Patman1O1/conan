# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_vector_tests
# Alias: containers::circular_vector_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_vector_tests)

# Target alias
add_executable(containers::circular_vector_tests
    ALIAS circular_vector_tests
)

# Target sources
target_sources(circular_vector_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/circular_vector_tests.cpp
)

# Target dependencies
target_link_libraries(circular_vector_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_vector_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_vector_iterator_tests
# Alias: containers::circular_vector::iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_vector_iterator_tests)

# Target alias
add_executable(containers::circular_vector::iterator_tests
    ALIAS circular_vector_iterator_tests
)

# Target sources
target_sources(circular_vector_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(circular_vector_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_vector_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
