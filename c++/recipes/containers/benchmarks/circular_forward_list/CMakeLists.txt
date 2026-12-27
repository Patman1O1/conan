# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_forward_list_benchmarks
# Alias: containers::circular_forward_list_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_forward_list_benchmarks)

# Target alias
add_executable(containers::circular_forward_list_benchmarks
    ALIAS circular_forward_list_benchmarks
)

# Target sources
target_sources(circular_forward_list_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/circular_forward_list_benchmarks.cpp
)

# Target dependencies
target_link_libraries(circular_forward_list_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
