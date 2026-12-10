# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)
enable_testing()

# ───────────────────────────────────────────────────────────────────────────── 
# Target: alignment_tests
# Alias: memory::alignment_tests
# Type: Executable
# Dependencies: GTest::gtest_main,
#               GTest::gmock_main,
#               memory::cpp_memory_headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(alignment_tests)

# Target alias
add_executable(memory::alignment_tests ALIAS alignment_tests)

# Target sources
target_sources(alignment_tests
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/alignment.cpp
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
