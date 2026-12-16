# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: btree_tests
# Alias: collections::btree_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(btree_tests)

# Target alias
add_executable(collections::btree_tests
    ALIAS btree_tests
)

# Target sources
target_sources(btree_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/btree_tests.cpp
)

# Target dependencies
target_link_libraries(btree_tests
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(btree_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: concepts_tests
# Alias: collections::detail::btree::concepts_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(concepts_tests)

# Target alias
add_executable(collections::detail::btree::concepts_tests
    ALIAS concepts_tests
)

# Target sources
target_sources(concepts_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/concepts_tests.cpp
)

# Target dependencies
target_link_libraries(concepts_tests
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(concepts_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: const_iterator_tests
# Alias: collections::detail::btree::const_iterator_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(const_iterator_tests)

# Target alias
add_executable(collections::detail::btree::const_iterator_tests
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
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(const_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: insert_return_type_tests
# Alias: collections::detail::btree::insert_return_type_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(insert_return_type_tests)

# Target alias
add_executable(collections::detail::btree::insert_return_type_tests
    ALIAS insert_return_type_tests
)

# Target sources
target_sources(insert_return_type_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/insert_return_type_tests.cpp
)

# Target dependencies
target_link_libraries(insert_return_type_tests
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(insert_return_type_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: iterator_tests
# Alias: collections::detail::btree::iterator_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(iterator_tests)

# Target alias
add_executable(collections::detail::btree::iterator_tests
    ALIAS iterator_tests
)

# Target sources
target_sources(iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(iterator_tests
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: node_base_tests
# Alias: collections::detail::btree::node_base_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(node_base_tests)

# Target alias
add_executable(collections::detail::btree::node_base_tests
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
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(node_base_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: node_handle_tests
# Alias: collections::detail::btree::node_handle_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(node_handle_tests)

# Target alias
add_executable(collections::detail::btree::node_handle_tests
    ALIAS node_handle_tests
)

# Target sources
target_sources(node_handle_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_handle_tests.cpp
)

# Target dependencies
target_link_libraries(node_handle_tests
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(node_handle_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: node_tests
# Alias: collections::detail::btree::node_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(node_tests)

# Target alias
add_executable(collections::detail::btree::node_tests
    ALIAS node_tests
)

# Target sources
target_sources(node_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/node_tests.cpp
)

# Target dependencies
target_link_libraries(node_tests
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(node_tests
    DISCOVERY_MODE PRE_TEST
)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: synth_three_way_fn_tests
# Alias: collections::detail::btree::synth_three_way_fn_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               collections::btree_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(synth_three_way_fn_tests)

# Target alias
add_executable(collections::detail::btree::synth_three_way_fn_tests
    ALIAS synth_three_way_fn_tests
)

# Target sources
target_sources(synth_three_way_fn_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/synth_three_way_fn_tests.cpp
)

# Target dependencies
target_link_libraries(synth_three_way_fn_tests
    PRIVATE
        collections::btree_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(synth_three_way_fn_tests
    DISCOVERY_MODE PRE_TEST
)
