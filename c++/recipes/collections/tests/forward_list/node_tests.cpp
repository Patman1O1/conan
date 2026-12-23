// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "collections/detail/forward_list/node.hpp"

namespace collections::detail::forward_list::node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using forward_list::node;

    namespace {
        // ── Constants ───────────────────────────────────────────────────────
        const auto dummy_node = reinterpret_cast<struct node_base*>(
            0xdeadbeef
        );

        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_is_default_constructible) {
        static_assert(std::is_default_constructible_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_not_trival) {
        static_assert(
            !std::is_trivially_default_constructible_v<struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<struct node<int>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_initializes_next) {
        static_assert(node<int>().next == nullptr);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_is_trivial) {
        static_assert(
            std::is_trivially_copy_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_is_nothrow) {
        static_assert(std::is_nothrow_copy_constructible_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_constructible) {
        static_assert(std::is_move_constructible_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_move_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_steals_resources) {

    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<struct node<int>>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment_is_assignable) {
        static_assert(std::is_copy_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment_is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment_is_nothrow) {
        static_assert(std::is_nothrow_copy_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_assignable) {
        static_assert(std::is_move_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_not_trivial) {
        static_assert(!std::is_trivially_move_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<struct node<int>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_steals_resources) {

    }

    TEST_F(operator_tests, move_assignment_handles_self_move) {
        struct node<int> n(0, dummy_node);
        struct node<int>& alias = n;

        n = std::move(alias);

        EXPECT_EQ(n.next, dummy_node);
    }

    TEST_F(operator_tests, equals_operator_true_case) {
        static_assert(node<int>{} == node<int>{});

        EXPECT_TRUE(node(0, dummy_node) == node(0, dummy_node));
    }

    TEST_F(operator_tests, equals_operator_false_case) {
        EXPECT_FALSE(node<int>{} == node(0, dummy_node));
        EXPECT_FALSE(node(0, dummy_node) == node<int>{});
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_next_true_case) {
        EXPECT_TRUE(node(0, dummy_node).has_next());
    }

    TEST_F(method_tests, has_next_false_case) {
        static_assert(!node{0}.has_next());

        SUCCEED();
    }
} // namespace collections::detail::forward_list::node_testing
