// ISO C Includes
#include <cstdint>

// ISO C++ Includes
#include <array>
#include <type_traits>
#include <stack>
#include <queue>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/node_base.hpp"

namespace collections::detail::btree::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};
        
        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class static_method_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Constants ─────────────────────────────────────────────────────── 
        const auto parent_node = reinterpret_cast<struct node_base*>(
            0x746e65726170
        );

        const auto left_node = reinterpret_cast<struct node_base*>(
            0x7466656c
        );

        const auto right_node = reinterpret_cast<struct node_base*>(
            0x7468676972
        );

        const std::array nodes = {
            node_base{nullptr, nullptr, nullptr},
            node_base{parent_node, nullptr, nullptr},
            node_base{nullptr, left_node, nullptr},
            node_base{parent_node, nullptr, right_node},
            node_base{nullptr, nullptr, right_node},
            node_base{parent_node, left_node, nullptr},
            node_base{nullptr, left_node, right_node},
            node_base{parent_node, left_node, right_node}
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_not_trivial) {
        static_assert(
            !std::is_trivially_default_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_constructible) {
        static_assert(std::is_default_constructible_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__initializes_fields) {
        constexpr struct node_base node{};

        static_assert(node.parent == nullptr);
        static_assert(node.left == nullptr);
        static_assert(node.right == nullptr);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__is_constructible) {
        static_assert(
            std::is_constructible_v<
                struct node_base,
                struct node_base*,
                struct node_base*,
                struct node_base*
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__initializes_fields) {
       
        const struct node_base node = {parent_node, left_node, right_node};

        EXPECT_EQ(node.parent, parent_node);
        EXPECT_EQ(node.left, left_node);
        EXPECT_EQ(node.right, right_node);
    }

    TEST_F(constructor_tests, copy_constructor__is_trivial) {
        static_assert(
            std::is_trivially_copy_constructible_v<struct node_base*>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_constructible) {
        static_assert(
            std::is_copy_constructible_v<struct node_base*>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_copy_constructible_v<struct node_base*>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_trivial) {
        static_assert(
            std::is_trivially_move_constructible_v<struct node_base*>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_constructible) {
        static_assert(
            std::is_move_constructible_v<struct node_base*>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_move_constructible_v<struct node_base*>
        );
        
        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__exchanges) {
        struct node_base src_node = {parent_node, left_node, right_node};
        const struct node_base dst_node = std::move(src_node);

        EXPECT_EQ(src_node.parent, nullptr);
        EXPECT_EQ(src_node.left, nullptr);
        EXPECT_EQ(src_node.right, nullptr);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<struct node_base*>);
        
        SUCCEED();
    }

    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<struct node_base*>);
        
        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<struct node_base*>);
        
        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<struct node_base>);
        
        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__is_assignable) {
        static_assert(std::is_copy_assignable_v<struct node_base>);
        
        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__is_nothrow) {
        static_assert(
            std::is_nothrow_copy_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_not_trivial) {
        static_assert(
            !std::is_trivially_move_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_assignable) {
        static_assert(
            std::is_move_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(
            std::is_nothrow_move_assignable_v<struct node_base>
        );
        
        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__self_movement) {
        struct node_base node = {parent_node, left_node, right_node};
        struct node_base& node_ref = node;
        node = std::move(node_ref);

        EXPECT_EQ(node, node);
    }

    TEST_F(operator_tests, move_assignment__exchanges) {
        struct node_base src_node = {parent_node, left_node, right_node};
        struct node_base dst_node;

        dst_node = std::move(src_node);

        EXPECT_EQ(src_node.parent, nullptr);
        EXPECT_EQ(src_node.left, nullptr);
        EXPECT_EQ(src_node.right, nullptr);
        EXPECT_EQ(dst_node.parent, parent_node);
        EXPECT_EQ(dst_node.left, left_node);
        EXPECT_EQ(dst_node.right, right_node);
    }

    TEST_F(operator_tests, comparison__true_cases) {
        for (const struct node_base node : nodes) {
            EXPECT_EQ(node, node);
        }
    }

    TEST_F(operator_tests, comparison__false_cases) {
        for (std::size_t i = 0; i < nodes.size(); ++i) {
            for (std::size_t j = i + 1; j < nodes.size(); ++j) {
                SCOPED_TRACE(
                    ::testing::Message() <<
                    "nodes[" << i << "] vs nodes[" << j << "]"
                );

                EXPECT_NE(nodes[i], nodes[j]);
                EXPECT_NE(nodes[j], nodes[i]);
            }
        }
    }

    // ── Static Method Tests ─────────────────────────────────────────────────

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_root__true_case) {
        constexpr struct node_base root;
        static_assert(root.is_root());

        SUCCEED();
    }

    TEST_F(method_tests, is_root__false_case) {
        auto root = reinterpret_cast<struct node_base*>(
            std::uintptr_t{0x400000}
        );
        const struct node_base node{root, nullptr, nullptr};

        EXPECT_FALSE(node.is_root());
    }
} // namespace collections::detail::btree::node_base_testing 
