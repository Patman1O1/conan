# ───────────────────────────────────────────────────────────────────────────── 
# Target: binary_heap_tests
# Alias: containers::binary_heap_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_heap_tests)

# Target alias
add_executable(containers::binary_heap_tests
    ALIAS binary_heap_tests
)

# Target sources
target_sources(binary_heap_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/binary_heap_tests.cpp
)

# Target dependencies
target_link_libraries(binary_heap_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(binary_heap_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: binary_heap_sift_tests
# Alias: containers::binary_heap::sift_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(binary_heap_sift_tests)

# Target alias
add_executable(containers::binary_heap::sift_tests
    ALIAS binary_heap_sift_tests
)

# Target sources
target_sources(binary_heap_sift_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/sift_tests.cpp
)

# Target dependencies
target_link_libraries(binary_heap_sift_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(binary_heap_sift_tests
    DISCOVERY_MODE PRE_TEST
)
