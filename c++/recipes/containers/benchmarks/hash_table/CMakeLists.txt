# ─────────────────────────────────────────────────────────────────────────────
# Target: hash_table_benchmarks
# Alias: containers::hash_table_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(hash_table_benchmarks)

# Target alias
add_executable(containers::hash_table_benchmarks
    ALIAS hash_table_benchmarks
)

# Target sources
target_sources(hash_table_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/hash_table_benchmarks.cpp
)

# Target dependencies
target_link_libraries(hash_table_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
