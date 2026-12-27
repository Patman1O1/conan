// ISO C Includes

// ISO C++ Includes
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/intrusive_circular_list/node_base.hpp"

namespace containers::detail::intrusive_circular_list::node_base_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using intrusive_circular_list::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_unlinked) {
        static_assert(std::is_nothrow_default_constructible_v<node_base>);

        const struct node_base node;

        EXPECT_EQ(node.links_.prev, nullptr);
        EXPECT_EQ(node.links_.next, nullptr);
    }

    TEST_F(constructor_tests, links_constructor__links) {
        struct node_base first;
        struct node_base last;
        const struct node_base node(&first, &last);

        EXPECT_EQ(node.links_.prev, &first);
        EXPECT_EQ(node.links_.next, &last);
    }

    TEST_F(constructor_tests, is_not_copyable_or_movable) {
        static_assert(!std::is_copy_constructible_v<node_base>);
        static_assert(!std::is_move_constructible_v<node_base>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<node_base>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, is_not_assignable) {
        static_assert(!std::is_copy_assignable_v<node_base>);
        static_assert(!std::is_move_assignable_v<node_base>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_prev_and_has_next) {
        struct node_base other;

        EXPECT_FALSE(other.links_.has_prev());
        EXPECT_FALSE(other.links_.has_next());

        const struct node_base first(nullptr, &other);
        EXPECT_FALSE(first.links_.has_prev());
        EXPECT_TRUE(first.links_.has_next());

        const struct node_base last(&other, nullptr);
        EXPECT_TRUE(last.links_.has_prev());
        EXPECT_FALSE(last.links_.has_next());
    }
} // namespace containers::detail::intrusive_circular_list::node_base_testing
