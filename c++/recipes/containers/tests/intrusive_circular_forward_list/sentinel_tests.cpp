// ISO C Includes

// ISO C++ Includes
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/intrusive_circular_forward_list/node_base.hpp"
#include "containers/detail/intrusive_circular_forward_list/sentinel.hpp"

namespace containers::detail::intrusive_circular_forward_list::sentinel_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using intrusive_circular_forward_list::next_around;

    using intrusive_circular_forward_list::node_base;

    using intrusive_circular_forward_list::sentinel;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<sentinel>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_closes_empty_ring) {
        const struct sentinel ring;

        EXPECT_FALSE(ring.links_.has_next());
        EXPECT_EQ(ring.head.links_.next, &ring);
    }

    TEST_F(constructor_tests, is_not_copyable_or_movable) {
        static_assert(!std::is_copy_constructible_v<sentinel>);

        static_assert(!std::is_move_constructible_v<sentinel>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<sentinel>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, is_not_assignable) {
        static_assert(!std::is_copy_assignable_v<sentinel>);

        static_assert(!std::is_move_assignable_v<sentinel>);

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, next_around_empty_ring) {
        struct sentinel ring;

        EXPECT_EQ(next_around(&ring), &ring);
        EXPECT_EQ(next_around(&ring.head), &ring);
    }

    TEST_F(function_tests, next_around_visits_every_node) {
        struct sentinel ring;
        struct node_base second(&ring);
        struct node_base first(&second);
        ring.head.links_.next = &first;

        EXPECT_EQ(next_around(&ring.head), &first);
        EXPECT_EQ(next_around(&first), &second);
        EXPECT_EQ(next_around(&second), &ring);
        EXPECT_EQ(next_around(&ring), &first);
    }

    TEST_F(function_tests, next_around_is_constexpr) {
        static_assert([] {
            struct sentinel ring;
            struct node_base only(&ring);
            ring.head.links_.next = &only;
            return next_around(&only) == &ring && next_around(&ring) == &only;
        }());

        SUCCEED();
    }
} // namespace containers::detail::intrusive_circular_forward_list::sentinel_testing
