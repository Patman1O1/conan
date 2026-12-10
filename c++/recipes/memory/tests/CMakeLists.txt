# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)
enable_testing()

# ───────────────────────────────────────────────────────────────────────────── 
# Target: alignment_tests
# Alias: memory::alignment_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               memory::memory_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(alignment_tests)

# Target alias
add_executable(memory::alignment_tests ALIAS alignment_tests)

# Target sources
target_sources(alignment_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/alignment_tests.cpp
)

# Target dependencies
target_link_libraries(alignment_tests
    PRIVATE
        memory::memory_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Test discovery
gtest_discover_tests(alignment_tests)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: layout_tests
# Alias: memory::layout_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               memory::memory_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(layout_tests)

# Target alias
add_executable(memory::layout_tests ALIAS layout_tests)

# Target sources
target_sources(layout_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/layout_tests.cpp
)

# Target dependencies
target_link_libraries(layout_tests
    PRIVATE
        memory::memory_headers
        GTest::gtest_main
        GTest::gmock_main
)

# Test discovery
gtest_discover_tests(layout_tests)
