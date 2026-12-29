// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <array>
#include <memory>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/b_plus_tree/branch_node.hpp"
#include "containers/detail/b_plus_tree/leaf_node.hpp"
#include "containers/detail/b_plus_tree/node_base.hpp"
#include "containers/detail/b_plus_tree/separator.hpp"

namespace containers::detail::b_plus_tree::branch_node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_plus_tree::branch_node;
    using b_plus_tree::leaf_node;
    using b_plus_tree::node_size;
    using b_plus_tree::separator;

    namespace {
        // ── `struct leaves` Definition ──────────────────────────────────────
        // Leaves to use as children. Each has its own index as its element.
        struct leaves {
            // ── Fields ──────────────────────────────────────────────────────
            std::array<struct leaf_node<int>, 4> nodes;

            // ── Constructors ────────────────────────────────────────────────
            leaves() {
                for (std::size_t i = 0; i < this->nodes.size(); ++i) {
                    std::construct_at(
                        &this->nodes.at(i).slots[0].value,
                        static_cast<int>(i)
                    );
                    this->nodes.at(i).count = 1;
                }
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto entry(
                const std::size_t index
            ) -> branch_node<int>::entry_type {
                struct leaf_node<int>* const leaf = &this->nodes.at(index);
                return {separator<int>(leaf), leaf};
            }
        };

        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class constant_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const struct branch_node<int> branch;

        EXPECT_FALSE(branch.is_leaf);
        EXPECT_EQ(branch.count, 0u);
        EXPECT_FALSE(branch.is_full());
        EXPECT_FALSE(branch.has_parent());
    }

    // ── Constant Tests ──────────────────────────────────────────────────────
    TEST_F(constant_tests, capacity) {
        static_assert(sizeof(struct branch_node<int>) <= node_size);
        static_assert(
            branch_node<int>::least_count == branch_node<int>::capacity / 2
        );

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, insert__keeps_order) {
        struct leaves leaves;
        struct branch_node<int> branch;

        branch.push_back(leaves.entry(1));
        branch.push_back(leaves.entry(3));
        branch.insert(0, leaves.entry(0));
        branch.insert(2, leaves.entry(2));

        EXPECT_EQ(branch.count, 4u);
        for (std::size_t i = 0; i < 4; ++i) {
            EXPECT_EQ(branch.child(i), &leaves.nodes.at(i));
            EXPECT_EQ(branch.child(i)->parent, &branch);
            EXPECT_EQ(branch.entry(i).separator.key(), static_cast<int>(i));
            EXPECT_EQ(branch.index_of(&leaves.nodes.at(i)), i);
        }
    }

    TEST_F(method_tests, erase) {
        struct leaves leaves;
        struct branch_node<int> branch;
        for (std::size_t i = 0; i < 4; ++i) {
            branch.push_back(leaves.entry(i));
        }

        branch.erase(1);
        branch.erase(2);

        EXPECT_EQ(branch.count, 2u);
        EXPECT_EQ(branch.child(0), &leaves.nodes.at(0));
        EXPECT_EQ(branch.child(1), &leaves.nodes.at(2));
        EXPECT_EQ(branch.entry(1).separator.key(), 2);
    }

    TEST_F(method_tests, is_full) {
        struct leaves leaves;
        struct branch_node<int> branch;
        while (branch.count < branch_node<int>::capacity) {
            EXPECT_FALSE(branch.is_full());
            branch.push_back(leaves.entry(0));
        }

        EXPECT_TRUE(branch.is_full());
    }
} // namespace containers::detail::b_plus_tree::branch_node_testing
