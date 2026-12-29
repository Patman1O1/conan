# ─────────────────────────────────────────────────────────────────────────────
# Target: avl_tree_benchmarks
# Alias: containers::avl_tree_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(avl_tree_benchmarks)

# Target alias
add_executable(containers::avl_tree_benchmarks
    ALIAS avl_tree_benchmarks
)

# Target sources
target_sources(avl_tree_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/avl_tree_benchmarks.cpp
)

# Target dependencies
target_link_libraries(avl_tree_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
