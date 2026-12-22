# ───────────────────────────────────────────────────────────────────────────── 
# Target: forward_list_tests
# Alias: collections::forward_list_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(forward_list_tests)

# Target alias
add_executable(collections::forward_list_tests ALIAS forward_list_tests)

# Target sources
target_sources(forward_list_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/forward_list_tests.cpp
)

# Target dependencies
target_link_libraries(forward_list_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(forward_list_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: node_base_tests
# Alias: collections::forward_list::node_base_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(node_base_tests)

# Target alias
add_executable(collections::forward_list::node_base_tests
        ALIAS node_base_tests
)

# Target sources
target_sources(node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(node_base_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(node_base_tests
        DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: node_tests
# Alias: collections::forward_list::node_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(node_tests)

# Target alias
add_executable(collections::forward_list::node_tests ALIAS node_tests)

# Target sources
target_sources(node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(node_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: node_handle_tests
# Alias: collections::forward_list::node_handle_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(node_handle_tests)

# Target alias
add_executable(collections::forward_list::node_tests
    ALIAS node_tests
)

# Target sources
target_sources(node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(node_handle_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: iterator_tests
# Alias: collections::forward_list::iterator_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(iterator_tests)

# Target alias
add_executable(collections::forward_list::iterator_tests ALIAS iterator_tests)

# Target sources
target_sources(iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(iterator_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: const_iterator_tests
# Alias: collections::forward_list::const_iterator_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(const_iterator_tests)

# Target alias
add_executable(collections::forward_list::const_iterator_tests
    ALIAS const_iterator_tests
)

# Target sources
target_sources(const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(const_iterator_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)