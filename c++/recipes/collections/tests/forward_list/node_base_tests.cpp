// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "collections/detail/forward_list/node_base.hpp"

namespace collections::detail::forward_list::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using forward_list::node_base;

    namespace {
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

    TEST_F(constructor_tests, default_constructor_initializes_next) {
        static_assert(node_base().next == nullptr);

        SUCCEED();
    }

    TEST_F(constructor_tests, next_constructor_is_constructible) {
        static_assert(
            std::is_constructible_v<struct node_base, struct node_base*>
        );

        static_assert(
            std::is_constructible_v<struct node_base, struct node_base* const>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, next_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_constructible_v<
                struct node_base,
                struct node_base*
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node_base,
                struct node_base* const
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, next_constructor_initializes_next) {
        const auto next = reinterpret_cast<struct node_base*>(0xdeadbeef);

        EXPECT_EQ(node_base(next).next, next);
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
        const auto next = reinterpret_cast<struct node_base*>(0xdeadbeef);
        struct node_base src = {next};

        // Test before the move
        EXPECT_EQ(src.next, next);

        const struct node_base dst = std::move(src);

        // Test after the move
        EXPECT_EQ(src.next, nullptr);
        EXPECT_EQ(dst.next, next);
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

    // ── Method Tests ────────────────────────────────────────────────────────


} // namespace collections::detail::forward_list::node_base_testing