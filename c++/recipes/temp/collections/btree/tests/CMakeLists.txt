# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)
enable_testing()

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

# Test discovery
gtest_discover_tests(btree_tests)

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

# Test discovery
gtest_discover_tests(const_iterator_tests)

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

# Test discovery
gtest_discover_tests(iterator_tests)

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

# Test discovery
gtest_discover_tests(node_base_tests)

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

# Test discovery
gtest_discover_tests(node_handle_tests)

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

# Test discovery
gtest_discover_tests(node_tests)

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

# Test discovery
gtest_discover_tests(synth_three_way_fn_tests)
