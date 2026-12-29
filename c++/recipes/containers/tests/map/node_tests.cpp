// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/map/node.hpp"

namespace containers::detail::map::node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using map::deferred_value;
    using map::node;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, in_place_constructor__forwards_arguments) {
        const struct node<std::string> text(std::in_place, 3u, 'x');
        const struct node<std::unique_ptr<int>> pointer(
            std::in_place,
            std::make_unique<int>(5)
        );

        EXPECT_EQ(text.value, "xxx");
        EXPECT_EQ(*pointer.value, 5);
        EXPECT_FALSE(text.has_parent());
        EXPECT_FALSE(text.has_left());
        EXPECT_FALSE(text.has_right());
    }

    TEST_F(constructor_tests, deferred_constructor__leaves_value) {
        std::allocator<struct node<std::string>> alloc;
        struct node<std::string>* const node = alloc.allocate(1);
        std::construct_at(node, deferred_value);

        EXPECT_FALSE(node->has_parent());

        std::construct_at(std::addressof(node->value), "abc");

        EXPECT_EQ(node->value, "abc");

        std::destroy_at(node);
        alloc.deallocate(node, 1);
    }

    TEST_F(constructor_tests, stays_in_place) {
        static_assert(!std::is_copy_constructible_v<node<int>>);
        static_assert(!std::is_move_constructible_v<node<int>>);
        static_assert(!std::is_copy_assignable_v<node<int>>);
        static_assert(!std::is_move_assignable_v<node<int>>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_value) {
        const auto value = std::make_shared<int>(1);

        {
            const struct node<std::shared_ptr<int>> node(
                std::in_place,
                value
            );

            EXPECT_EQ(value.use_count(), 2);
        }

        EXPECT_EQ(value.use_count(), 1);
        static_assert(std::is_trivially_destructible_v<node<int>>);
    }
} // namespace containers::detail::map::node_testing
