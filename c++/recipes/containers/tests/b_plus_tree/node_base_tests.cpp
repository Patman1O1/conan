// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_plus_tree/node_base.hpp"

namespace containers::detail::b_plus_tree::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_plus_tree::least_capacity;
    using b_plus_tree::node_base;
    using b_plus_tree::node_size;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, constructor__has_no_parent) {
        const struct node_base leaf(true);
        const struct node_base branch(false);

        EXPECT_TRUE(leaf.is_leaf);
        EXPECT_FALSE(branch.is_leaf);
        EXPECT_EQ(leaf.count, 0u);
        EXPECT_FALSE(leaf.has_parent());
        static_assert(!std::is_copy_constructible_v<struct node_base>);
        static_assert(!std::is_copy_assignable_v<struct node_base>);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_parent) {
        struct node_base parent(false);
        struct node_base node(true);

        node.parent = &parent;

        EXPECT_TRUE(node.has_parent());
    }

    TEST_F(method_tests, capacity_for) {
        constexpr std::size_t header = 32;

        EXPECT_EQ(
            node_base::capacity_for(header, 8),
            (node_size - header) / 8
        );

        // Large items still get a few to a node.
        EXPECT_EQ(node_base::capacity_for(header, 10'000), least_capacity);
    }
} // namespace containers::detail::b_plus_tree::node_base_testing
