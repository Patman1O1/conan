# ─────────────────────────────────────────────────────────────────────────────
# Target: intrusive_circular_forward_list_benchmarks
# Alias: containers::intrusive_circular_forward_list_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(intrusive_circular_forward_list_benchmarks)

# Target alias
add_executable(containers::intrusive_circular_forward_list_benchmarks
    ALIAS intrusive_circular_forward_list_benchmarks
)

# Target sources
target_sources(intrusive_circular_forward_list_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/intrusive_circular_forward_list_benchmarks.cpp
)

# Target dependencies
target_link_libraries(intrusive_circular_forward_list_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
