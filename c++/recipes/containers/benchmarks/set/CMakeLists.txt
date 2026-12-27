# ─────────────────────────────────────────────────────────────────────────────
# Target: set_benchmarks
# Alias: containers::set_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               containers::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(set_benchmarks)

# Target alias
add_executable(containers::set_benchmarks
    ALIAS set_benchmarks
)

# Target sources
target_sources(set_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/set_benchmarks.cpp
)

# Target dependencies
target_link_libraries(set_benchmarks
    PRIVATE
        benchmark::benchmark_main
        containers::headers
)
