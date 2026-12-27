# ───────────────────────────────────────────────────────────────────────────── 
# Target: b_tree_tests
# Alias: containers::b_tree_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(b_tree_tests)

# Target alias
add_executable(containers::b_tree_tests
    ALIAS b_tree_tests
)

# Target sources
target_sources(b_tree_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/b_tree_tests.cpp
)

# Target dependencies
target_link_libraries(b_tree_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(b_tree_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: b_tree_node_tests
# Alias: containers::b_tree::node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(b_tree_node_tests)

# Target alias
add_executable(containers::b_tree::node_tests
    ALIAS b_tree_node_tests
)

# Target sources
target_sources(b_tree_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(b_tree_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(b_tree_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: b_tree_branch_node_tests
# Alias: containers::b_tree::branch_node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(b_tree_branch_node_tests)

# Target alias
add_executable(containers::b_tree::branch_node_tests
    ALIAS b_tree_branch_node_tests
)

# Target sources
target_sources(b_tree_branch_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/branch_node_tests.cpp
)

# Target dependencies
target_link_libraries(b_tree_branch_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(b_tree_branch_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: b_tree_position_tests
# Alias: containers::b_tree::position_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(b_tree_position_tests)

# Target alias
add_executable(containers::b_tree::position_tests
    ALIAS b_tree_position_tests
)

# Target sources
target_sources(b_tree_position_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/position_tests.cpp
)

# Target dependencies
target_link_libraries(b_tree_position_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(b_tree_position_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: b_tree_node_handle_tests
# Alias: containers::b_tree::node_handle_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(b_tree_node_handle_tests)

# Target alias
add_executable(containers::b_tree::node_handle_tests
    ALIAS b_tree_node_handle_tests
)

# Target sources
target_sources(b_tree_node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(b_tree_node_handle_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(b_tree_node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: b_tree_const_iterator_tests
# Alias: containers::b_tree::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(b_tree_const_iterator_tests)

# Target alias
add_executable(containers::b_tree::const_iterator_tests
    ALIAS b_tree_const_iterator_tests
)

# Target sources
target_sources(b_tree_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(b_tree_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(b_tree_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
