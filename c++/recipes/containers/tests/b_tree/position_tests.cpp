// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <memory>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_tree/branch_node.hpp"
#include "containers/detail/b_tree/node.hpp"
#include "containers/detail/b_tree/position.hpp"

namespace containers::detail::b_tree::position_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_tree::branch_node;
    using b_tree::node;
    using b_tree::position;

    namespace {
        // ── `struct nodes` Definition ───────────────────────────────────────
        // A tree of three levels, which holds the numbers from 0 to 7:
        //
        //            3
        //        /       \.
        //       1         6
        //     /   \     /   \.
        //    0     2  4,5    7
        struct nodes {
            // ── Fields ──────────────────────────────────────────────────────
            struct branch_node<int> root;

            struct branch_node<int> branches[2];

            struct node<int> leaves[4];

            // ── Constructors ────────────────────────────────────────────────
            nodes() {
                push_back(this->root, 3);
                push_back(this->branches[0], 1);
                push_back(this->branches[1], 6);
                push_back(this->leaves[0], 0);
                push_back(this->leaves[1], 2);
                push_back(this->leaves[2], 4);
                push_back(this->leaves[2], 5);
                push_back(this->leaves[3], 7);
                for (std::size_t i = 0; i < 2; ++i) {
                    this->root.set_child(i, &this->branches[i]);
                    this->branches[0].set_child(i, &this->leaves[i]);
                    this->branches[1].set_child(i, &this->leaves[2 + i]);
                }
            }

            // ── Static Methods ──────────────────────────────────────────────
            static void push_back(struct node<int>& to, const int value) {
                std::construct_at(&to.slots[to.count].value, value);
                ++to.count;
            }
        };

        // ── Test Fixtures ───────────────────────────────────────────────────
        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, null_position) {
        const struct position<int> null;

        EXPECT_FALSE(null.has_value());
        EXPECT_EQ(null.next(), null);
        EXPECT_EQ(null.previous(), null);
        EXPECT_EQ(null.normalized(), null);
    }

    TEST_F(method_tests, next) {
        struct nodes nodes;
        struct position<int> where{&nodes.leaves[0], 0};

        for (int i = 0; i < 8; ++i) {
            ASSERT_TRUE(where.has_value());
            EXPECT_EQ(where.value(), i);
            where = where.next();
        }

        // It stops at the end.
        const struct position<int> end{&nodes.leaves[3], 1};
        EXPECT_FALSE(where.has_value());
        EXPECT_EQ(where, end);
        EXPECT_EQ(where.next(), end);
    }

    TEST_F(method_tests, previous) {
        struct nodes nodes;
        struct position<int> where{&nodes.leaves[3], 1};

        for (int i = 7; i >= 0; --i) {
            where = where.previous();
            ASSERT_TRUE(where.has_value());
            EXPECT_EQ(where.value(), i);
        }

        // It stops at the start.
        const struct position<int> first{&nodes.leaves[0], 0};
        EXPECT_EQ(where, first);
        EXPECT_EQ(where.previous(), first);
    }

    TEST_F(method_tests, normalized) {
        struct nodes nodes;
        const auto normalized = [&](
            const std::size_t leaf,
            const std::size_t index
        ) {
            return position<int>{&nodes.leaves[leaf], index}.normalized();
        };

        // The element after a leaf may be any number of levels up.
        EXPECT_EQ(normalized(0, 1), (position<int>{&nodes.branches[0], 0}));
        EXPECT_EQ(normalized(1, 1), (position<int>{&nodes.root, 0}));
        EXPECT_EQ(normalized(2, 2), (position<int>{&nodes.branches[1], 0}));

        // Only the last leaf's end is a position of its own.
        EXPECT_EQ(normalized(3, 1), (position<int>{&nodes.leaves[3], 1}));
        EXPECT_EQ(normalized(2, 1), (position<int>{&nodes.leaves[2], 1}));
    }
} // namespace containers::detail::b_tree::position_testing
