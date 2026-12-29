# ─────────────────────────────────────────────────────────────────────────────
# Target: binary_heap_benchmarks
# Alias: containers::binary_heap_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_heap_benchmarks)

# Target alias
add_executable(containers::binary_heap_benchmarks
    ALIAS binary_heap_benchmarks
)

# Target sources
target_sources(binary_heap_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/binary_heap_benchmarks.cpp
)

# Target dependencies
target_link_libraries(binary_heap_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
