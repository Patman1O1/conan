# ─────────────────────────────────────────────────────────────────────────────
# Target: set_tests
# Alias: containers::set_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(set_tests)

# Target alias
add_executable(containers::set_tests
    ALIAS set_tests
)

# Target sources
target_sources(set_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/set_tests.cpp
)

# Target dependencies
target_link_libraries(set_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(set_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: set_node_base_tests
# Alias: containers::set::node_base_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(set_node_base_tests)

# Target alias
add_executable(containers::set::node_base_tests
        ALIAS set_node_base_tests
)

# Target sources
target_sources(set_node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(set_node_base_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(set_node_base_tests
        DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: set_node_tests
# Alias: containers::set::node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(set_node_tests)

# Target alias
add_executable(containers::set::node_tests
    ALIAS set_node_tests
)

# Target sources
target_sources(set_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(set_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(set_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: set_node_handle_tests
# Alias: containers::set::node_handle_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(set_node_handle_tests)

# Target alias
add_executable(containers::set::node_handle_tests
    ALIAS set_node_handle_tests
)

# Target sources
target_sources(set_node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(set_node_handle_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(set_node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: set_const_iterator_tests
# Alias: containers::set::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(set_const_iterator_tests)

# Target alias
add_executable(containers::set::const_iterator_tests
    ALIAS set_const_iterator_tests
)

# Target sources
target_sources(set_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(set_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(set_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)
