# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_binary_search_tree_tests
# Alias: containers::intrusive_binary_search_tree_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_binary_search_tree_tests)

# Target alias
add_executable(containers::intrusive_binary_search_tree_tests
    ALIAS intrusive_binary_search_tree_tests
)

# Target sources
target_sources(intrusive_binary_search_tree_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/intrusive_binary_search_tree_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_binary_search_tree_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_binary_search_tree_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_binary_search_tree_links_tests
# Alias: containers::intrusive_binary_search_tree::links_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_binary_search_tree_links_tests)

# Target alias
add_executable(containers::intrusive_binary_search_tree::links_tests
    ALIAS intrusive_binary_search_tree_links_tests
)

# Target sources
target_sources(intrusive_binary_search_tree_links_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/links_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_binary_search_tree_links_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_binary_search_tree_links_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_binary_search_tree_hook_tests
# Alias: containers::intrusive_binary_search_tree::hook_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_binary_search_tree_hook_tests)

# Target alias
add_executable(containers::intrusive_binary_search_tree::hook_tests
    ALIAS intrusive_binary_search_tree_hook_tests
)

# Target sources
target_sources(intrusive_binary_search_tree_hook_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/hook_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_binary_search_tree_hook_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_binary_search_tree_hook_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_binary_search_tree_iterator_tests
# Alias: containers::intrusive_binary_search_tree::iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_binary_search_tree_iterator_tests)

# Target alias
add_executable(containers::intrusive_binary_search_tree::iterator_tests
    ALIAS intrusive_binary_search_tree_iterator_tests
)

# Target sources
target_sources(intrusive_binary_search_tree_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_binary_search_tree_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_binary_search_tree_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_binary_search_tree_const_iterator_tests
# Alias: containers::intrusive_binary_search_tree::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_binary_search_tree_const_iterator_tests)

# Target alias
add_executable(containers::intrusive_binary_search_tree::const_iterator_tests
    ALIAS intrusive_binary_search_tree_const_iterator_tests
)

# Target sources
target_sources(intrusive_binary_search_tree_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(intrusive_binary_search_tree_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(intrusive_binary_search_tree_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
