# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: gtest_targets
# Alias: collections::collections_test
# Type: Interface Library
# Dependencies: GTest::gmock_main,
#               GTest::gtest_main
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(gtest_targets INTERFACE)

# Target alias
add_library(collections::gtest_targets ALIAS gtest_targets)

# Target dependencies
target_link_libraries(gtest_targets
    INTERFACE
        GTest::gmock_main
        GTest::gtest_main
)

# ── Subdirectories ───────────────────────────────────────────────────────────
add_subdirectory(array)
add_subdirectory(circular_array)
add_subdirectory(vector)
