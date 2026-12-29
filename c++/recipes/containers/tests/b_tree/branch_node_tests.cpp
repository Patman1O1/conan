// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <array>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_tree/branch_node.hpp"
#include "containers/detail/b_tree/node.hpp"

namespace containers::detail::b_tree::branch_node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_tree::as_branch;
    using b_tree::branch_node;
    using b_tree::node;

    namespace {
        // ── Type Aliases ────────────────────────────────────────────────────
        // Leaves to use as children.
        using leaves = std::array<struct node<int>, 4>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty_branch) {
        const struct branch_node<int> branch;

        EXPECT_FALSE(branch.is_leaf);
        EXPECT_EQ(branch.count, 0u);
        EXPECT_FALSE(branch.is_full());
        EXPECT_FALSE(branch.has_parent());
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, set_child) {
        leaves leaves;
        struct branch_node<int> branch;

        branch.set_child(0, &leaves.at(0));
        branch.set_child(1, &leaves.at(1));

        EXPECT_EQ(branch.child(0), &leaves.at(0));
        EXPECT_EQ(branch.child(1), &leaves.at(1));
        EXPECT_EQ(leaves.at(1).parent, &branch);
        EXPECT_EQ(branch.index_of(&leaves.at(0)), 0u);
        EXPECT_EQ(branch.index_of(&leaves.at(1)), 1u);
    }

    TEST_F(method_tests, insert_child__keeps_order) {
        leaves leaves;
        struct branch_node<int> branch;

        branch.set_child(0, &leaves.at(1));
        branch.insert_child(1, &leaves.at(3));
        ++branch.count;
        branch.insert_child(0, &leaves.at(0));
        ++branch.count;
        branch.insert_child(2, &leaves.at(2));
        ++branch.count;

        for (std::size_t i = 0; i < leaves.size(); ++i) {
            EXPECT_EQ(branch.child(i), &leaves.at(i));
            EXPECT_EQ(branch.child(i)->parent, &branch);
            EXPECT_EQ(branch.index_of(&leaves.at(i)), i);
        }
    }

    TEST_F(method_tests, erase_child) {
        leaves leaves;
        struct branch_node<int> branch;
        for (std::size_t i = 0; i < leaves.size(); ++i) {
            branch.set_child(i, &leaves.at(i));
        }
        branch.count = leaves.size() - 1;

        branch.erase_child(1);
        --branch.count;
        branch.erase_child(2);
        --branch.count;

        EXPECT_EQ(branch.child(0), &leaves.at(0));
        EXPECT_EQ(branch.child(1), &leaves.at(2));
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, as_branch) {
        struct branch_node<int> branch;
        struct node<int>* const base = &branch;

        EXPECT_EQ(as_branch(base), &branch);
    }
} // namespace containers::detail::b_tree::branch_node_testing
