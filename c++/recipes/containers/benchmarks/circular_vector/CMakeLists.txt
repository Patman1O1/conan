# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_vector_benchmarks
# Alias: containers::circular_vector_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_vector_benchmarks)

# Target alias
add_executable(containers::circular_vector_benchmarks
    ALIAS circular_vector_benchmarks
)

# Target sources
target_sources(circular_vector_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/circular_vector_benchmarks.cpp
)

# Target dependencies
target_link_libraries(circular_vector_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
