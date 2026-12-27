# ───────────────────────────────────────────────────────────────────────────── 
# Target: list_tests
# Alias: containers::list_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_tests)

# Target alias
add_executable(containers::list_tests ALIAS list_tests)

# Target sources
target_sources(list_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/list_tests.cpp
)

# Target dependencies
target_link_libraries(list_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(list_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: list_node_base_tests
# Alias: containers::list::node_base_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_node_base_tests)

# Target alias
add_executable(containers::list::node_base_tests
        ALIAS list_node_base_tests
)

# Target sources
target_sources(list_node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(list_node_base_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(list_node_base_tests
        DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: list_node_tests
# Alias: containers::list::node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_node_tests)

# Target alias
add_executable(containers::list::node_tests ALIAS list_node_tests)

# Target sources
target_sources(list_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(list_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(list_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: list_node_handle_tests
# Alias: containers::list::node_handle_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_node_handle_tests)

# Target alias
add_executable(containers::list::node_handle_tests
    ALIAS list_node_handle_tests
)

# Target sources
target_sources(list_node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(list_node_handle_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(list_node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: list_iterator_tests
# Alias: containers::list::iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_iterator_tests)

# Target alias
add_executable(containers::list::iterator_tests ALIAS list_iterator_tests)

# Target sources
target_sources(list_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(list_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(list_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: list_const_iterator_tests
# Alias: containers::list::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_const_iterator_tests)

# Target alias
add_executable(containers::list::const_iterator_tests
    ALIAS list_const_iterator_tests
)

# Target sources
target_sources(list_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(list_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(list_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
