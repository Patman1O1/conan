# ─────────────────────────────────────────────────────────────────────────────
# Target: list_benchmarks
# Alias: containers::list_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(list_benchmarks)

# Target alias
add_executable(containers::list_benchmarks ALIAS list_benchmarks)

# Target sources
target_sources(list_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/list_benchmarks.cpp
)

# Target dependencies
target_link_libraries(list_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
