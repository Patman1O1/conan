# ─────────────────────────────────────────────────────────────────────────────
# Target: b_plus_tree_benchmarks
# Alias: containers::b_plus_tree_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(b_plus_tree_benchmarks)

# Target alias
add_executable(containers::b_plus_tree_benchmarks
    ALIAS b_plus_tree_benchmarks
)

# Target sources
target_sources(b_plus_tree_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/b_plus_tree_benchmarks.cpp
)

# Target dependencies
target_link_libraries(b_plus_tree_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
