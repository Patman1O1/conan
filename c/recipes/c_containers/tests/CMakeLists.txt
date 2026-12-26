# ── Settings ─────────────────────────────────────────────────────────────────
enable_language(CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: gtest_targets
# Alias: c_containers::gtest_targets
# Type: Interface Library
# Dependencies: GTest::gmock_main,
#               GTest::gtest_main
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(gtest_targets INTERFACE)

# Target alias
add_library(c_containers::gtest_targets ALIAS gtest_targets)

# Target dependencies
target_link_libraries(gtest_targets
    INTERFACE
        GTest::gmock_main
        GTest::gtest_main
)

# ── Subdirectories ───────────────────────────────────────────────────────────
