// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_plus_tree/leaf_node.hpp"
#include "containers/detail/b_plus_tree/node_base.hpp"

namespace containers::detail::b_plus_tree::leaf_node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_plus_tree::leaf_node;
    using b_plus_tree::least_capacity;
    using b_plus_tree::node_size;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class constant_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        // Its slots are empty, so the element type needs no constructor.
        struct unconstructible {
            unconstructible() = delete;
        };
        const struct leaf_node<struct unconstructible> leaf;

        EXPECT_TRUE(leaf.is_leaf);
        EXPECT_EQ(leaf.count, 0u);
        EXPECT_FALSE(leaf.is_full());
        EXPECT_FALSE(leaf.has_parent());
        EXPECT_EQ(leaf.previous, nullptr);
        EXPECT_EQ(leaf.next, nullptr);
    }

    // ── Constant Tests ──────────────────────────────────────────────────────
    TEST_F(constant_tests, capacity) {
        struct large {
            std::byte bytes[1'000];
        };

        static_assert(sizeof(struct leaf_node<int>) <= node_size);
        static_assert(sizeof(struct leaf_node<int>) > node_size - 8);
        static_assert(
            leaf_node<int>::least_count == leaf_node<int>::capacity / 2
        );
        static_assert(
            leaf_node<struct large>::capacity == least_capacity
        );

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        struct leaf_node<int> leaf;
        std::construct_at(&leaf.slots[1].value, 5);

        leaf.value(1) += 1;

        EXPECT_EQ(leaf.value(1), 6);
        EXPECT_EQ(&leaf.value(1), &leaf.slots[1].value);
    }

    TEST_F(method_tests, is_full) {
        struct leaf_node<int> leaf;

        leaf.count = leaf_node<int>::capacity - 1;

        EXPECT_FALSE(leaf.is_full());

        ++leaf.count;

        EXPECT_TRUE(leaf.is_full());
    }

    TEST_F(method_tests, link_after) {
        struct leaf_node<int> first;
        struct leaf_node<int> second;
        struct leaf_node<int> third;

        third.link_after(&first);
        second.link_after(&first);

        EXPECT_EQ(first.previous, nullptr);
        EXPECT_EQ(first.next, &second);
        EXPECT_EQ(second.previous, &first);
        EXPECT_EQ(second.next, &third);
        EXPECT_EQ(third.previous, &second);
        EXPECT_EQ(third.next, nullptr);
    }

    TEST_F(method_tests, unlink) {
        struct leaf_node<int> first;
        struct leaf_node<int> second;
        struct leaf_node<int> third;
        second.link_after(&first);
        third.link_after(&second);

        second.unlink();

        EXPECT_EQ(first.next, &third);
        EXPECT_EQ(third.previous, &first);
        EXPECT_EQ(second.previous, nullptr);
        EXPECT_EQ(second.next, nullptr);

        third.unlink();

        EXPECT_EQ(first.next, nullptr);
    }
} // namespace containers::detail::b_plus_tree::leaf_node_testing
