# ── Google Test ──────────────────────────────────────────────────────────────
include(GoogleTest)

# ───────────────────────────────────────────────────────────────────────────── 
# Target: gtest_targets
# Alias: containers::gtest_targets
# Type: Interface Library
# Dependencies: GTest::gmock_main,
#               GTest::gtest_main
# ─────────────────────────────────────────────────────────────────────────────
# Target definition
add_library(gtest_targets INTERFACE)

# Target alias
add_library(containers::gtest_targets ALIAS gtest_targets)

# Target dependencies
target_link_libraries(gtest_targets
    INTERFACE
        GTest::gmock_main
        GTest::gtest_main
)

# ── Subdirectories ───────────────────────────────────────────────────────────
add_subdirectory(array)
add_subdirectory(avl_tree)
add_subdirectory(b_plus_tree)
add_subdirectory(b_tree)
add_subdirectory(binary_heap)
add_subdirectory(binary_search_tree)
add_subdirectory(circular_array)
add_subdirectory(circular_forward_list)
add_subdirectory(circular_inplace_vector)
add_subdirectory(circular_list)
add_subdirectory(circular_vector)
add_subdirectory(deque)
add_subdirectory(forward_list)
add_subdirectory(hash_table)
add_subdirectory(inplace_vector)
add_subdirectory(intrusive_avl_tree)
add_subdirectory(intrusive_binary_search_tree)
add_subdirectory(intrusive_circular_forward_list)
add_subdirectory(intrusive_circular_list)
add_subdirectory(intrusive_forward_list)
add_subdirectory(intrusive_list)
add_subdirectory(list)
add_subdirectory(map)
add_subdirectory(priority_queue)
add_subdirectory(queue)
add_subdirectory(set)
add_subdirectory(stack)
add_subdirectory(vector)
