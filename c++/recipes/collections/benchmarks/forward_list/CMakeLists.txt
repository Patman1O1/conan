# ─────────────────────────────────────────────────────────────────────────────
# Target: forward_list_benchmarks
# Alias: collections::forward_list_benchmarks
# Type: Executable
# Dependencies: benchmark::benchmark_main,
#               collections::headers
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(forward_list_benchmarks)

# Target alias
add_executable(collections::forward_list_benchmarks ALIAS forward_list_benchmarks)

# Target sources
target_sources(forward_list_benchmarks
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/forward_list_benchmarks.cpp
)

# Target dependencies
target_link_libraries(forward_list_benchmarks
    PRIVATE
        benchmark::benchmark_main
        collections::headers
)
