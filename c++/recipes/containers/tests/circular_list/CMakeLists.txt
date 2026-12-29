# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_list_tests
# Alias: containers::circular_list_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_list_tests)

# Target alias
add_executable(containers::circular_list_tests
    ALIAS circular_list_tests
)

# Target sources
target_sources(circular_list_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/circular_list_tests.cpp
)

# Target dependencies
target_link_libraries(circular_list_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_list_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_list_node_base_tests
# Alias: containers::circular_list::node_base_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_list_node_base_tests)

# Target alias
add_executable(containers::circular_list::node_base_tests
    ALIAS circular_list_node_base_tests
)

# Target sources
target_sources(circular_list_node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(circular_list_node_base_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_list_node_base_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_list_node_tests
# Alias: containers::circular_list::node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_list_node_tests)

# Target alias
add_executable(containers::circular_list::node_tests
    ALIAS circular_list_node_tests
)

# Target sources
target_sources(circular_list_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(circular_list_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_list_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_list_sentinel_tests
# Alias: containers::circular_list::sentinel_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_list_sentinel_tests)

# Target alias
add_executable(containers::circular_list::sentinel_tests
    ALIAS circular_list_sentinel_tests
)

# Target sources
target_sources(circular_list_sentinel_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/sentinel_tests.cpp
)

# Target dependencies
target_link_libraries(circular_list_sentinel_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_list_sentinel_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_list_iterator_tests
# Alias: containers::circular_list::iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_list_iterator_tests)

# Target alias
add_executable(containers::circular_list::iterator_tests
    ALIAS circular_list_iterator_tests
)

# Target sources
target_sources(circular_list_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(circular_list_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_list_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_list_const_iterator_tests
# Alias: containers::circular_list::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_list_const_iterator_tests)

# Target alias
add_executable(containers::circular_list::const_iterator_tests
    ALIAS circular_list_const_iterator_tests
)

# Target sources
target_sources(circular_list_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(circular_list_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_list_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
