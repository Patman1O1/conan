// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/hash_table/node_base.hpp"

namespace containers::detail::hash_table::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using hash_table::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__has_no_link) {
        const struct node_base node;

        EXPECT_EQ(node.next, nullptr);
        EXPECT_EQ(node.hash, 0u);
        static_assert(std::is_nothrow_default_constructible_v<node_base>);
    }

    TEST_F(constructor_tests, link_and_hash_constructor) {
        struct node_base next;
        const struct node_base with_link(&next);
        const struct node_base with_hash(&next, 7);

        EXPECT_EQ(with_link.next, &next);
        EXPECT_EQ(with_link.hash, 0u);
        EXPECT_EQ(with_hash.next, &next);
        EXPECT_EQ(with_hash.hash, 7u);
        static_assert(
            !std::is_convertible_v<struct node_base*, struct node_base>
        );
    }

    TEST_F(constructor_tests, copy_and_move_constructors) {
        struct node_base next;
        struct node_base src_node(&next, 7);
        const struct node_base copy = src_node;

        EXPECT_EQ(copy, src_node);

        const struct node_base moved = std::move(src_node);

        EXPECT_EQ(moved, copy);
        EXPECT_EQ(src_node, node_base());
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_and_move_assignment) {
        struct node_base next;
        struct node_base src_node(&next, 7);
        struct node_base copy;
        struct node_base moved;

        copy = src_node;

        EXPECT_EQ(copy, src_node);

        moved = std::move(src_node);

        EXPECT_EQ(moved, copy);
        EXPECT_EQ(src_node, node_base());

        auto& self = moved;
        moved = std::move(self);

        EXPECT_EQ(moved, copy);
    }

    TEST_F(operator_tests, equality__compares_link_and_hash) {
        struct node_base next;

        EXPECT_EQ(node_base(&next, 7), node_base(&next, 7));
        EXPECT_NE(node_base(&next, 7), node_base(nullptr, 7));
        EXPECT_NE(node_base(&next, 7), node_base(&next, 8));
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_next) {
        struct node_base next;

        EXPECT_TRUE(node_base(&next).has_next());
        EXPECT_FALSE(next.has_next());
    }
} // namespace containers::detail::hash_table::node_base_testing
