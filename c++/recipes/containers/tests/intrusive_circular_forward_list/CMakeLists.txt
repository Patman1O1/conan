# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_tests
# Alias: containers::intrusive_circular_forward_list_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_tests)

# Target alias
add_executable(containers::intrusive_circular_forward_list_tests
    ALIAS intrusive_circular_forward_list_tests
)

# Target sources
target_sources(intrusive_circular_forward_list_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/intrusive_circular_forward_list_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_circular_forward_list_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_node_base_tests
# Alias: containers::intrusive_circular_forward_list::node_base_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_node_base_tests)

# Target alias
add_executable(containers::intrusive_circular_forward_list::node_base_tests
    ALIAS intrusive_circular_forward_list_node_base_tests
)

# Target sources
target_sources(intrusive_circular_forward_list_node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_node_base_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_circular_forward_list_node_base_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_hook_tests
# Alias: containers::intrusive_circular_forward_list::hook_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_hook_tests)

# Target alias
add_executable(containers::intrusive_circular_forward_list::hook_tests
    ALIAS intrusive_circular_forward_list_hook_tests
)

# Target sources
target_sources(intrusive_circular_forward_list_hook_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/hook_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_hook_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_circular_forward_list_hook_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_node_traits_tests
# Alias: containers::intrusive_circular_forward_list::node_traits_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_node_traits_tests)

# Target alias
add_executable(containers::intrusive_circular_forward_list::node_traits_tests
    ALIAS intrusive_circular_forward_list_node_traits_tests
)

# Target sources
target_sources(intrusive_circular_forward_list_node_traits_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_traits_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_node_traits_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_circular_forward_list_node_traits_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_sentinel_tests
# Alias: containers::intrusive_circular_forward_list::sentinel_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_sentinel_tests)

# Target alias
add_executable(containers::intrusive_circular_forward_list::sentinel_tests
    ALIAS intrusive_circular_forward_list_sentinel_tests
)

# Target sources
target_sources(intrusive_circular_forward_list_sentinel_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/sentinel_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_sentinel_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_circular_forward_list_sentinel_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_iterator_tests
# Alias: containers::intrusive_circular_forward_list::iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_iterator_tests)

# Target alias
add_executable(containers::intrusive_circular_forward_list::iterator_tests
    ALIAS intrusive_circular_forward_list_iterator_tests
)

# Target sources
target_sources(intrusive_circular_forward_list_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_circular_forward_list_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_const_iterator_tests
# Alias: containers::intrusive_circular_forward_list::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_const_iterator_tests)

# Target alias
add_executable(containers::intrusive_circular_forward_list::const_iterator_tests
    ALIAS intrusive_circular_forward_list_const_iterator_tests
)

# Target sources
target_sources(intrusive_circular_forward_list_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_circular_forward_list_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
