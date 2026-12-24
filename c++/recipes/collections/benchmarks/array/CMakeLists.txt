# ─────────────────────────────────────────────────────────────────────────────
# Target: array_benchmarks
# Alias: collections::array_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               collections::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(array_benchmarks)

# Target alias
add_executable(collections::array_benchmarks ALIAS array_benchmarks)

# Target sources
target_sources(array_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/array_benchmarks.cpp
)

# Target dependencies
target_link_libraries(array_benchmarks
    PRIVATE
        benchmark::benchmark_main
        collections::headers
)
