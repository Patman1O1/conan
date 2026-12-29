// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/circular_list/node_base.hpp"

namespace containers::detail::circular_list::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using circular_list::node_base;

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
        static_assert(std::is_default_constructible_v<node_base>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_not_trival) {
        static_assert(
            !std::is_trivially_default_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<struct node_base>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_initializes_links) {
        static_assert(node_base().prev == nullptr);
        static_assert(node_base().next == nullptr);

        SUCCEED();
    }

    TEST_F(constructor_tests, links_constructor_is_constructible) {
        static_assert(
            std::is_constructible_v<
                struct node_base,
                struct node_base*,
                struct node_base*
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node_base,
                struct node_base* const,
                struct node_base* const
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, links_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_constructible_v<
                struct node_base,
                struct node_base*,
                struct node_base*
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node_base,
                struct node_base* const,
                struct node_base* const
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, links_constructor_initializes_links) {
        struct node_base other;
        const struct node_base node(dummy_node, &other);

        EXPECT_EQ(node.prev, dummy_node);
        EXPECT_EQ(node.next, &other);
    }

    TEST_F(constructor_tests, copy_constructor_is_constructible) {
        static_assert(std::is_copy_constructible_v<struct node_base>);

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
        auto src = node_base{dummy_node, dummy_node};

        // Test before the move
        EXPECT_EQ(src.prev, dummy_node);
        EXPECT_EQ(src.next, dummy_node);

        const struct node_base dst = std::move(src);

        // Test after the move
        EXPECT_EQ(src.prev, nullptr);
        EXPECT_EQ(src.next, nullptr);
        EXPECT_EQ(dst.prev, dummy_node);
        EXPECT_EQ(dst.next, dummy_node);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<struct node_base>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment_is_assignable) {
        static_assert(std::is_copy_assignable_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment_is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment_is_nothrow) {
        static_assert(std::is_nothrow_copy_assignable_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_assignable) {
        static_assert(std::is_move_assignable_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_not_trivial) {
        static_assert(!std::is_trivially_move_assignable_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<struct node_base>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_steals_resources) {
        struct node_base src{dummy_node, dummy_node};
        struct node_base dst;

        EXPECT_EQ(src.prev, dummy_node);
        EXPECT_EQ(src.next, dummy_node);

        dst = std::move(src);

        EXPECT_EQ(src.prev, nullptr);
        EXPECT_EQ(src.next, nullptr);
        EXPECT_EQ(dst.prev, dummy_node);
        EXPECT_EQ(dst.next, dummy_node);
    }

    TEST_F(operator_tests, move_assignment_handles_self_move) {
        struct node_base node(dummy_node, dummy_node);
        struct node_base& alias = node;

        node = std::move(alias);

        EXPECT_EQ(node.next, dummy_node);
    }

    TEST_F(operator_tests, equals_operator_true_case) {
        static_assert(node_base{} == node_base{});

        EXPECT_TRUE(
            (node_base{dummy_node, dummy_node} ==
                node_base{dummy_node, dummy_node})
        );

        SUCCEED();
    }

    TEST_F(operator_tests, equals_operator_false_case) {
        EXPECT_FALSE((node_base{} == node_base{dummy_node, dummy_node}));

        EXPECT_FALSE((node_base{dummy_node, dummy_node} == node_base{}));

        EXPECT_FALSE(
            (node_base{dummy_node, nullptr} ==
                node_base{nullptr, dummy_node})
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_prev) {
        EXPECT_TRUE((node_base{dummy_node, nullptr}.has_prev()));
        EXPECT_FALSE((node_base{nullptr, dummy_node}.has_prev()));
    }

    TEST_F(method_tests, has_next_true_case) {
        EXPECT_TRUE((node_base{nullptr, dummy_node}.has_next()));
    }

    TEST_F(method_tests, has_next_false_case) {
        static_assert(!node_base{}.has_next());

        SUCCEED();
    }
} // namespace containers::detail::circular_list::node_base_testing
