# ─────────────────────────────────────────────────────────────────────────────
# Target: map_benchmarks
# Alias: containers::map_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(map_benchmarks)

# Target alias
add_executable(containers::map_benchmarks
    ALIAS map_benchmarks
)

# Target sources
target_sources(map_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/map_benchmarks.cpp
)

# Target dependencies
target_link_libraries(map_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
