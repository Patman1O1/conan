# ─────────────────────────────────────────────────────────────────────────────
# Target: deque_benchmarks
# Alias: containers::deque_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(deque_benchmarks)

# Target alias
add_executable(containers::deque_benchmarks
    ALIAS deque_benchmarks
)

# Target sources
target_sources(deque_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/deque_benchmarks.cpp
)

# Target dependencies
target_link_libraries(deque_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
