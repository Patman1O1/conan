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
#include "containers/detail/hash_table/node.hpp"
#include "containers/detail/hash_table/node_base.hpp"

namespace containers::detail::hash_table::node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using hash_table::deferred_value;
    using hash_table::node;
    using hash_table::node_base;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__value_initializes) {
        const struct node<int> node;

        EXPECT_EQ(node.value, 0);
        EXPECT_EQ(node.hash, 0u);
        EXPECT_FALSE(node.has_next());
    }

    TEST_F(constructor_tests, value_and_links_constructors) {
        struct node_base next;
        const std::string value = "abc";
        const struct node<std::string> from_value(value);
        const struct node<std::string> with_links(value, &next, 7);

        EXPECT_EQ(from_value.value, "abc");
        EXPECT_FALSE(from_value.has_next());
        EXPECT_EQ(with_links.value, "abc");
        EXPECT_EQ(with_links.next, &next);
        EXPECT_EQ(with_links.hash, 7u);
    }

    TEST_F(constructor_tests, in_place_constructors__forward_arguments) {
        struct node_base next;
        const struct node<std::string> in_place(std::in_place, 3, 'x');
        const struct node<std::unique_ptr<int>> with_links(
            &next,
            7,
            std::in_place,
            std::make_unique<int>(5)
        );

        EXPECT_EQ(in_place.value, "xxx");
        EXPECT_EQ(*with_links.value, 5);
        EXPECT_EQ(with_links.next, &next);
        EXPECT_EQ(with_links.hash, 7u);
    }

    TEST_F(constructor_tests, deferred_constructor__leaves_value) {
        std::allocator<struct node<std::string>> alloc;
        struct node<std::string>* const node = alloc.allocate(1);
        std::construct_at(node, deferred_value);

        EXPECT_FALSE(node->has_next());

        std::construct_at(std::addressof(node->value), "abc");

        EXPECT_EQ(node->value, "abc");

        std::destroy_at(node);
        alloc.deallocate(node, 1);
    }

    TEST_F(constructor_tests, copy_and_move_constructors) {
        struct node_base next;
        struct node<std::string> src_node("abc", &next, 7);
        const struct node<std::string> copy = src_node;

        EXPECT_EQ(copy, src_node);

        const struct node<std::string> moved = std::move(src_node);

        EXPECT_EQ(moved, copy);
        EXPECT_FALSE(src_node.has_next());
        static_assert(std::is_trivially_copy_constructible_v<node<int>>);
        static_assert(
            !std::is_copy_constructible_v<node<std::unique_ptr<int>>>
        );
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_value) {
        const auto value = std::make_shared<int>(1);

        {
            const struct node<std::shared_ptr<int>> node(value);

            EXPECT_EQ(value.use_count(), 2);
        }

        EXPECT_EQ(value.use_count(), 1);
        static_assert(std::is_trivially_destructible_v<node<int>>);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_and_move_assignment) {
        struct node_base next;
        struct node<std::string> src_node("abc", &next, 7);
        struct node<std::string> copy;
        struct node<std::string> moved;

        copy = src_node;

        EXPECT_EQ(copy, src_node);

        moved = std::move(src_node);

        EXPECT_EQ(moved, copy);
        EXPECT_FALSE(src_node.has_next());
    }

    TEST_F(operator_tests, equality__compares_links_and_value) {
        struct node_base other;
        const struct node<int> node(1);

        EXPECT_EQ(node, hash_table::node<int>(1));
        EXPECT_NE(node, hash_table::node<int>(2));
        EXPECT_NE(node, hash_table::node<int>(1, &other));
        EXPECT_NE(node, hash_table::node<int>(1, nullptr, 7));
    }
} // namespace containers::detail::hash_table::node_testing
