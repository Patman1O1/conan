# ─────────────────────────────────────────────────────────────────────────────
# Target: priority_queue_benchmarks
# Alias: containers::priority_queue_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(priority_queue_benchmarks)

# Target alias
add_executable(containers::priority_queue_benchmarks
    ALIAS priority_queue_benchmarks
)

# Target sources
target_sources(priority_queue_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/priority_queue_benchmarks.cpp
)

# Target dependencies
target_link_libraries(priority_queue_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
