// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_tree/branch_node.hpp"
#include "containers/detail/b_tree/node.hpp"

namespace containers::detail::b_tree::node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_tree::branch_node;
    using b_tree::least_capacity;
    using b_tree::node;
    using b_tree::node_size;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class constant_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty_leaf) {
        // Its slots are empty, so the element type needs no constructor.
        struct unconstructible {
            unconstructible() = delete;
        };
        const struct node<struct unconstructible> leaf;

        EXPECT_TRUE(leaf.is_leaf);
        EXPECT_EQ(leaf.count, 0u);
        EXPECT_FALSE(leaf.is_full());
        EXPECT_FALSE(leaf.has_parent());
        static_assert(!std::is_copy_constructible_v<struct node<int>>);
        static_assert(!std::is_copy_assignable_v<struct node<int>>);
    }

    // ── Constant Tests ──────────────────────────────────────────────────────
    TEST_F(constant_tests, capacity) {
        struct large {
            std::byte bytes[1'000];
        };

        static_assert(sizeof(struct node<int>) <= node_size);
        static_assert(sizeof(struct node<int>) > node_size - 8);

        // Large elements still get a few to a node.
        static_assert(node<struct large>::capacity == least_capacity);

        SUCCEED();
    }

    TEST_F(constant_tests, least_count) {
        constexpr auto fits = []<typename T>(const std::type_identity<T>) {
            constexpr std::size_t capacity = node<T>::capacity;
            constexpr std::size_t least_count = node<T>::least_count;

            // Both halves of a split node hold enough, and so does a node
            // merged from two that no longer do.
            return least_count > 0 &&
                2 * least_count + 1 <= capacity &&
                2 * least_count + 2 >= capacity;
        };

        static_assert(fits(std::type_identity<char>()));
        static_assert(fits(std::type_identity<int>()));
        static_assert(fits(std::type_identity<std::byte[122]>()));
        static_assert(fits(std::type_identity<std::byte[97]>()));
        static_assert(fits(std::type_identity<std::byte[1'000]>()));

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_parent) {
        struct branch_node<int> parent;
        struct node<int> leaf;

        leaf.parent = &parent;

        EXPECT_TRUE(leaf.has_parent());
    }

    TEST_F(method_tests, value) {
        struct node<int> leaf;
        std::construct_at(&leaf.slots[1].value, 5);

        leaf.value(1) += 1;

        EXPECT_EQ(leaf.value(1), 6);
        EXPECT_EQ(&leaf.value(1), &leaf.slots[1].value);
    }

    TEST_F(method_tests, is_full) {
        struct node<int> leaf;

        leaf.count = node<int>::capacity - 1;

        EXPECT_FALSE(leaf.is_full());

        ++leaf.count;

        EXPECT_TRUE(leaf.is_full());
    }
} // namespace containers::detail::b_tree::node_testing
