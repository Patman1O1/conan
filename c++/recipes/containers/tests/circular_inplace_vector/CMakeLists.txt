# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_inplace_vector_tests
# Alias: containers::circular_inplace_vector_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_inplace_vector_tests)

# Target alias
add_executable(containers::circular_inplace_vector_tests
    ALIAS circular_inplace_vector_tests
)

# Target sources
target_sources(circular_inplace_vector_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/circular_inplace_vector_tests.cpp
)

# Target dependencies
target_link_libraries(circular_inplace_vector_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_inplace_vector_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_inplace_vector_iterator_tests
# Alias: containers::circular_inplace_vector::iterator_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_inplace_vector_iterator_tests)

# Target alias
add_executable(containers::circular_inplace_vector::iterator_tests
    ALIAS circular_inplace_vector_iterator_tests
)

# Target sources
target_sources(circular_inplace_vector_iterator_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/iterator_tests.cpp
)

# Target dependencies
target_link_libraries(circular_inplace_vector_iterator_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_inplace_vector_iterator_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_inplace_vector_optional_reference_tests
# Alias: containers::circular_inplace_vector::optional_reference_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_inplace_vector_optional_reference_tests)

# Target alias
add_executable(containers::circular_inplace_vector::optional_reference_tests
    ALIAS circular_inplace_vector_optional_reference_tests
)

# Target sources
target_sources(circular_inplace_vector_optional_reference_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/optional_reference_tests.cpp
)

# Target dependencies
target_link_libraries(circular_inplace_vector_optional_reference_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_inplace_vector_optional_reference_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_inplace_vector_slot_tests
# Alias: containers::circular_inplace_vector::slot_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_inplace_vector_slot_tests)

# Target alias
add_executable(containers::circular_inplace_vector::slot_tests
    ALIAS circular_inplace_vector_slot_tests
)

# Target sources
target_sources(circular_inplace_vector_slot_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/slot_tests.cpp
)

# Target dependencies
target_link_libraries(circular_inplace_vector_slot_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_inplace_vector_slot_tests
    DISCOVERY_MODE PRE_TEST
)

# ─────────────────────────────────────────────────────────────────────────────
# Target: circular_inplace_vector_storage_tests
# Alias: containers::circular_inplace_vector::storage_tests
# Type: Executable
# Dependencies: containers::gtest_targets,
#               containers::header
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_executable(circular_inplace_vector_storage_tests)

# Target alias
add_executable(containers::circular_inplace_vector::storage_tests
    ALIAS circular_inplace_vector_storage_tests
)

# Target sources
target_sources(circular_inplace_vector_storage_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/storage_tests.cpp
)

# Target dependencies
target_link_libraries(circular_inplace_vector_storage_tests
    PRIVATE
        containers::gtest_targets
        containers::headers
)

# Register every Google Test case with CTest. Discovery runs when the tests
# run, in the same environment, so shared libraries from Conan are found.
gtest_discover_tests(circular_inplace_vector_storage_tests
    DISCOVERY_MODE PRE_TEST
)
