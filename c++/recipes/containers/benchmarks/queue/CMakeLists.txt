# ─────────────────────────────────────────────────────────────────────────────
# Target: queue_benchmarks
# Alias: containers::queue_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(queue_benchmarks)

# Target alias
add_executable(containers::queue_benchmarks
    ALIAS queue_benchmarks
)

# Target sources
target_sources(queue_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/queue_benchmarks.cpp
)

# Target dependencies
target_link_libraries(queue_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
