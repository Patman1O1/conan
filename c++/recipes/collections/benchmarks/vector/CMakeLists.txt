# ─────────────────────────────────────────────────────────────────────────────
# Target: vector_benchmarks
# Alias: collections::vector_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               collections::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(vector_benchmarks)

# Target alias
add_executable(collections::vector_benchmarks ALIAS vector_benchmarks)

# Target sources
target_sources(vector_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vector_benchmarks.cpp
)

# Target dependencies
target_link_libraries(vector_benchmarks
    PRIVATE
        benchmark::benchmark_main
        collections::headers
)
