# ─────────────────────────────────────────────────────────────────────────────
# Target: binary_search_tree_benchmarks
# Alias: containers::binary_search_tree_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_search_tree_benchmarks)

# Target alias
add_executable(containers::binary_search_tree_benchmarks
    ALIAS binary_search_tree_benchmarks
)

# Target sources
target_sources(binary_search_tree_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/binary_search_tree_benchmarks.cpp
)

# Target dependencies
target_link_libraries(binary_search_tree_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
