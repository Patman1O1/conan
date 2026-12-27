# ───────────────────────────────────────────────────────────────────────────── 
# Target: binary_search_tree_tests
# Alias: containers::binary_search_tree_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_search_tree_tests)

# Target alias
add_executable(containers::binary_search_tree_tests
    ALIAS binary_search_tree_tests
)

# Target sources
target_sources(binary_search_tree_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/binary_search_tree_tests.cpp
)

# Target dependencies
target_link_libraries(binary_search_tree_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(binary_search_tree_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: binary_search_tree_node_base_tests
# Alias: containers::binary_search_tree::node_base_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_search_tree_node_base_tests)

# Target alias
add_executable(containers::binary_search_tree::node_base_tests
        ALIAS binary_search_tree_node_base_tests
)

# Target sources
target_sources(binary_search_tree_node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(binary_search_tree_node_base_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(binary_search_tree_node_base_tests
        DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: binary_search_tree_node_tests
# Alias: containers::binary_search_tree::node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_search_tree_node_tests)

# Target alias
add_executable(containers::binary_search_tree::node_tests
    ALIAS binary_search_tree_node_tests
)

# Target sources
target_sources(binary_search_tree_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(binary_search_tree_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(binary_search_tree_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: binary_search_tree_node_handle_tests
# Alias: containers::binary_search_tree::node_handle_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_search_tree_node_handle_tests)

# Target alias
add_executable(containers::binary_search_tree::node_handle_tests
    ALIAS binary_search_tree_node_handle_tests
)

# Target sources
target_sources(binary_search_tree_node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(binary_search_tree_node_handle_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(binary_search_tree_node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: binary_search_tree_const_iterator_tests
# Alias: containers::binary_search_tree::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_search_tree_const_iterator_tests)

# Target alias
add_executable(containers::binary_search_tree::const_iterator_tests
    ALIAS binary_search_tree_const_iterator_tests
)

# Target sources
target_sources(binary_search_tree_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(binary_search_tree_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(binary_search_tree_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
