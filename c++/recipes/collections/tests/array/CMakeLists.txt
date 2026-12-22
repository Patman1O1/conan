# ───────────────────────────────────────────────────────────────────────────── 
# Target: array_tests
# Alias: collections::array_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::header
# ─────────────────────────────────────────────────────────────────────────────
add_executable(collections::array_tests ALIAS array_tests)

# Target sources
target_sources(array_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/array_tests.cpp
)

# Target dependencies
target_link_libraries(array_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
)
