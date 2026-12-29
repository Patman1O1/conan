# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_avl_tree_benchmarks
# Alias: containers::intrusive_avl_tree_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_avl_tree_benchmarks)

# Target alias
add_executable(containers::intrusive_avl_tree_benchmarks
    ALIAS intrusive_avl_tree_benchmarks
)

# Target sources
target_sources(intrusive_avl_tree_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/intrusive_avl_tree_benchmarks.cpp
)

# Target dependencies
target_link_libraries(intrusive_avl_tree_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
