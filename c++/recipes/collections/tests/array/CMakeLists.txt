# ───────────────────────────────────────────────────────────────────────────── 
<<<<<<<< HEAD:c++/recipes/collections/tests/array/CMakeLists.txt
# Target: array_tests
# Alias: collections::array_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::headers
========
# Target: gtest_targets
# Alias: collections::collections_test
# Type: Interface Library
# Dependencies: GTest::gmock_main,
#               GTest::gtest_main
>>>>>>>> devel/c++/collections/vector:c++/recipes/collections/tests/CMakeLists.txt
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(gtest_targets INTERFACE)

# Target alias
<<<<<<<< HEAD:c++/recipes/collections/tests/array/CMakeLists.txt
add_executable(collections::array_tests ALIAS array_tests)

# Target sources
target_sources(array_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/array_tests.cpp
)

# Target dependencies
target_link_libraries(array_tests
    PRIVATE
        collections::gtest_targets
        collections::headers
========
add_library(collections::gtest_targets ALIAS gtest_targets)

# Target dependencies
target_link_libraries(gtest_targets
    INTERFACE
        GTest::gmock_main
        GTest::gtest_main
>>>>>>>> devel/c++/collections/vector:c++/recipes/collections/tests/CMakeLists.txt
)

# ── Subdirectories ───────────────────────────────────────────────────────────
add_subdirectory(vector)
