# ───────────────────────────────────────────────────────────────────────────── 
# Target: avl_tree_tests
# Alias: containers::avl_tree_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(avl_tree_tests)

# Target alias
add_executable(containers::avl_tree_tests
    ALIAS avl_tree_tests
)

# Target sources
target_sources(avl_tree_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/avl_tree_tests.cpp
)

# Target dependencies
target_link_libraries(avl_tree_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(avl_tree_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: avl_tree_node_base_tests
# Alias: containers::avl_tree::node_base_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(avl_tree_node_base_tests)

# Target alias
add_executable(containers::avl_tree::node_base_tests
        ALIAS avl_tree_node_base_tests
)

# Target sources
target_sources(avl_tree_node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(avl_tree_node_base_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(avl_tree_node_base_tests
        DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: avl_tree_node_tests
# Alias: containers::avl_tree::node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(avl_tree_node_tests)

# Target alias
add_executable(containers::avl_tree::node_tests
    ALIAS avl_tree_node_tests
)

# Target sources
target_sources(avl_tree_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(avl_tree_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(avl_tree_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: avl_tree_node_handle_tests
# Alias: containers::avl_tree::node_handle_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(avl_tree_node_handle_tests)

# Target alias
add_executable(containers::avl_tree::node_handle_tests
    ALIAS avl_tree_node_handle_tests
)

# Target sources
target_sources(avl_tree_node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(avl_tree_node_handle_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(avl_tree_node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: avl_tree_const_iterator_tests
# Alias: containers::avl_tree::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(avl_tree_const_iterator_tests)

# Target alias
add_executable(containers::avl_tree::const_iterator_tests
    ALIAS avl_tree_const_iterator_tests
)

# Target sources
target_sources(avl_tree_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(avl_tree_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(avl_tree_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
