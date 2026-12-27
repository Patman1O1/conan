# ─────────────────────────────────────────────────────────────────────────────
# Target: stack_benchmarks
# Alias: containers::stack_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(stack_benchmarks)

# Target alias
add_executable(containers::stack_benchmarks
    ALIAS stack_benchmarks
)

# Target sources
target_sources(stack_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/stack_benchmarks.cpp
)

# Target dependencies
target_link_libraries(stack_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
