# ─────────────────────────────────────────────────────────────────────────────
# Target: inplace_vector_benchmarks
# Alias: containers::inplace_vector_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(inplace_vector_benchmarks)

# Target alias
add_executable(containers::inplace_vector_benchmarks
    ALIAS inplace_vector_benchmarks
)

# Target sources
target_sources(inplace_vector_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/inplace_vector_benchmarks.cpp
)

# Target dependencies
target_link_libraries(inplace_vector_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
