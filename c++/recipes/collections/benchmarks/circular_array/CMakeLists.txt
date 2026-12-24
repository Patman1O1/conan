# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_array_benchmarks
# Alias: collections::circular_array_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               collections::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_array_benchmarks)

# Target alias
add_executable(collections::circular_array_benchmarks ALIAS circular_array_benchmarks)

# Target sources
target_sources(circular_array_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/circular_array_benchmarks.cpp
)

# Target dependencies
target_link_libraries(circular_array_benchmarks
    PRIVATE
        benchmark::benchmark_main
        collections::headers
)
