// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_plus_tree/leaf_node.hpp"
#include "containers/detail/b_plus_tree/position.hpp"

namespace containers::detail::b_plus_tree::position_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_plus_tree::leaf_node;
    using b_plus_tree::position;

    namespace {
        // ── `struct leaves` Definition ──────────────────────────────────────
        // Two linked leaves, which hold 0 and 1, and then 2.
        struct leaves {
            // ── Fields ──────────────────────────────────────────────────────
            struct leaf_node<int> first;

            struct leaf_node<int> second;

            // ── Constructors ────────────────────────────────────────────────
            leaves() {
                std::construct_at(&this->first.slots[0].value, 0);
                std::construct_at(&this->first.slots[1].value, 1);
                std::construct_at(&this->second.slots[0].value, 2);
                this->first.count = 2;
                this->second.count = 1;
                this->second.link_after(&this->first);
            }
        };

        // ── Test Fixtures ───────────────────────────────────────────────────
        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, null_position) {
        const struct position<int> null;

        EXPECT_FALSE(null.has_value());
        EXPECT_TRUE(null.is_first());
        EXPECT_EQ(null.next(), null);
        EXPECT_EQ(null.previous(), null);
        EXPECT_EQ(null.normalized(), null);
    }

    TEST_F(method_tests, next_and_previous) {
        struct leaves leaves;
        const struct position<int> first{&leaves.first, 0};
        const struct position<int> second{&leaves.first, 1};
        const struct position<int> third{&leaves.second, 0};
        const struct position<int> end{&leaves.second, 1};

        EXPECT_EQ(first.value(), 0);
        EXPECT_EQ(third.value(), 2);
        EXPECT_FALSE(end.has_value());

        EXPECT_EQ(first.next(), second);
        EXPECT_EQ(second.next(), third);
        EXPECT_EQ(third.next(), end);
        EXPECT_EQ(end.next(), end);

        EXPECT_EQ(end.previous(), third);
        EXPECT_EQ(third.previous(), second);
        EXPECT_EQ(second.previous(), first);
        EXPECT_EQ(first.previous(), first);

        EXPECT_TRUE(first.is_first());
        EXPECT_FALSE(third.is_first());
    }

    TEST_F(method_tests, normalized) {
        struct leaves leaves;
        const struct position<int> third{&leaves.second, 0};
        const struct position<int> end{&leaves.second, 1};

        // Only the last leaf's end is a position of its own.
        EXPECT_EQ((position<int>{&leaves.first, 2}.normalized()), third);
        EXPECT_EQ(third.normalized(), third);
        EXPECT_EQ(end.normalized(), end);
    }
} // namespace containers::detail::b_plus_tree::position_testing
