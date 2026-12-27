# ─────────────────────────────────────────────────────────────────────────────
# Target: inplace_vector_tests
# Alias: containers::inplace_vector_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(inplace_vector_tests)

# Target alias
add_executable(containers::inplace_vector_tests
    ALIAS inplace_vector_tests
)

# Target sources
target_sources(inplace_vector_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/inplace_vector_tests.cpp
)

# Target dependencies
target_link_libraries(inplace_vector_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(inplace_vector_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: inplace_vector_optional_reference_tests
# Alias: containers::inplace_vector::optional_reference_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(inplace_vector_optional_reference_tests)

# Target alias
add_executable(containers::inplace_vector::optional_reference_tests
    ALIAS inplace_vector_optional_reference_tests
)

# Target sources
target_sources(inplace_vector_optional_reference_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/optional_reference_tests.cpp
)

# Target dependencies
target_link_libraries(inplace_vector_optional_reference_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(inplace_vector_optional_reference_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: inplace_vector_storage_tests
# Alias: containers::inplace_vector::storage_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(inplace_vector_storage_tests)

# Target alias
add_executable(containers::inplace_vector::storage_tests
    ALIAS inplace_vector_storage_tests
)

# Target sources
target_sources(inplace_vector_storage_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/storage_tests.cpp
)

# Target dependencies
target_link_libraries(inplace_vector_storage_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(inplace_vector_storage_tests
    DISCOVERY_MODE PRE_TEST
)
