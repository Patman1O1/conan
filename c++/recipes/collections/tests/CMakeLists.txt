# ───────────────────────────────────────────────────────────────────────────── 
<<<<<<< HEAD
<<<<<<<< HEAD:c++/recipes/collections/tests/CMakeLists.txt
=======
<<<<<<<< HEAD:c++/recipes/collections/tests/array/CMakeLists.txt
# Target: array_tests
# Alias: collections::array_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::headers
========
>>>>>>> devel/c++/collections/vector
# Target: gtest_targets
# Alias: collections::collections_test
# Type: Interface Library
# Dependencies: GTest::gmock_main,
#               GTest::gtest_main
<<<<<<< HEAD
========
# Target: vector_tests
# Alias: collections::vector_tests
# Type: Executable
# Dependencies: collections::gtest_targets,
#               collections::headers
>>>>>>>> devel/c++/collections/vector:c++/recipes/collections/tests/vector/CMakeLists.txt
=======
>>>>>>>> devel/c++/collections/vector:c++/recipes/collections/tests/CMakeLists.txt
>>>>>>> devel/c++/collections/vector
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(gtest_targets INTERFACE)

# Target alias
<<<<<<< HEAD
<<<<<<<< HEAD:c++/recipes/collections/tests/CMakeLists.txt
=======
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
>>>>>>> devel/c++/collections/vector
add_library(collections::gtest_targets ALIAS gtest_targets)

# Target dependencies
target_link_libraries(gtest_targets
    INTERFACE
        GTest::gmock_main
        GTest::gtest_main
<<<<<<< HEAD
========
add_executable(collections::vector_tests ALIAS vector_tests)

# Target sources
target_sources(vector_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/vector_tests.cpp
)

# Target dependencies
target_link_libraries(vector_tests
    PRIVATE
    	collections::gtest_targets
	collections::headers
>>>>>>>> devel/c++/collections/vector:c++/recipes/collections/tests/vector/CMakeLists.txt
)

# ── Subdirectories ───────────────────────────────────────────────────────────
add_subdirectory(array)
add_subdirectory(circular_array)
=======
>>>>>>>> devel/c++/collections/vector:c++/recipes/collections/tests/CMakeLists.txt
)

# ── Subdirectories ───────────────────────────────────────────────────────────
add_subdirectory(vector)
>>>>>>> devel/c++/collections/vector
