# ───────────────────────────────────────────────────────────────────────────── 
# Target: hash_table_tests
# Alias: containers::hash_table_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_tests)

# Target alias
add_executable(containers::hash_table_tests
    ALIAS hash_table_tests
)

# Target sources
target_sources(hash_table_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/hash_table_tests.cpp
)

# Target dependencies
target_link_libraries(hash_table_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hash_table_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: hash_table_node_base_tests
# Alias: containers::hash_table::node_base_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_node_base_tests)

# Target alias
add_executable(containers::hash_table::node_base_tests
        ALIAS hash_table_node_base_tests
)

# Target sources
target_sources(hash_table_node_base_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_base_tests.cpp
)

# Target dependencies
target_link_libraries(hash_table_node_base_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hash_table_node_base_tests
        DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: hash_table_node_tests
# Alias: containers::hash_table::node_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_node_tests)

# Target alias
add_executable(containers::hash_table::node_tests
    ALIAS hash_table_node_tests
)

# Target sources
target_sources(hash_table_node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(hash_table_node_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hash_table_node_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: hash_table_node_handle_tests
# Alias: containers::hash_table::node_handle_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_node_handle_tests)

# Target alias
add_executable(containers::hash_table::node_handle_tests
    ALIAS hash_table_node_handle_tests
)

# Target sources
target_sources(hash_table_node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(hash_table_node_handle_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hash_table_node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: hash_table_const_iterator_tests
# Alias: containers::hash_table::const_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_const_iterator_tests)

# Target alias
add_executable(containers::hash_table::const_iterator_tests
    ALIAS hash_table_const_iterator_tests
)

# Target sources
target_sources(hash_table_const_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(hash_table_const_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hash_table_const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: hash_table_const_local_iterator_tests
# Alias: containers::hash_table::const_local_iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_const_local_iterator_tests)

# Target alias
add_executable(containers::hash_table::const_local_iterator_tests
    ALIAS hash_table_const_local_iterator_tests
)

# Target sources
target_sources(hash_table_const_local_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/const_local_iterator_tests.cpp
)

# Target dependencies
target_link_libraries(hash_table_const_local_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hash_table_const_local_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: hash_table_bucket_index_tests
# Alias: containers::hash_table::bucket_index_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_bucket_index_tests)

# Target alias
add_executable(containers::hash_table::bucket_index_tests
    ALIAS hash_table_bucket_index_tests
)

# Target sources
target_sources(hash_table_bucket_index_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/bucket_index_tests.cpp
)

# Target dependencies
target_link_libraries(hash_table_bucket_index_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(hash_table_bucket_index_tests
    DISCOVERY_MODE PRE_TEST
)
