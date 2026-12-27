// ISO C Includes

// ISO C++ Includes
#include <string>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/circular_list/node.hpp"

namespace containers::detail::circular_list::node_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using circular_list::node;

    namespace {
        // ── `struct dummy_type` Definition ──────────────────────────────────
        template<typename T>
        struct dummy_type {
            // ── Fields ──────────────────────────────────────────────────────
            T x, y, z;
        };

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

        static_assert(std::is_default_constructible_v<struct node<double>>);

        static_assert(
            std::is_default_constructible_v<struct node<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_not_trival) {
        static_assert(
            !std::is_trivially_default_constructible_v<struct node<int>>
        );

        static_assert(
            !std::is_trivially_default_constructible_v<struct node<double>>
        );

        static_assert(
            !std::is_trivially_default_constructible_v<
                struct node<std::string>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<struct node<int>>
        );

        static_assert(
            std::is_nothrow_default_constructible_v<struct node<double>>
        );

        static_assert(
            std::is_nothrow_default_constructible_v<struct node<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_initializes_values) {
        static_assert(node<int>{}.value == 0);
        static_assert(node<int>{}.next == nullptr);

        static_assert(node<double>{}.value == 0.0);
        static_assert(node<double>{}.next == nullptr);

        static_assert(node<std::string>{}.value.empty());
        static_assert(node<std::string>{}.next == nullptr);

        SUCCEED();
    }

    TEST_F(constructor_tests, const_ref_constructor_is_constructible) {
        static_assert(std::is_constructible_v<struct node<int>, const int&>);

        static_assert(
            std::is_constructible_v<struct node<double>, const double&>
        );

        static_assert(
            std::is_constructible_v<
                struct node<std::string>,
                const std::string&
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, const_ref_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_constructible_v<struct node<int>, const int&>
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<double>,
                const double&
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<std::string>,
                const std::string&
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, const_ref_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_constructible_v<struct node<int>, const int&>
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<double>,
                const double&
            >
        );

        static_assert(
            !std::is_nothrow_constructible_v<
                struct node<std::string>,
                const std::string&
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, const_ref_constructor_initializes_values) {
        static_assert(node{1}.value == 1);
        static_assert(node{1}.next == nullptr);

        static_assert(node{3.14}.value == 3.14);
        static_assert(node{3.14}.next == nullptr);

        EXPECT_EQ(
            node{std::string{"Hello world"}}.value,
            std::string{"Hello world"}
        );
        EXPECT_EQ(
            node{std::string{"Hello world"}}.next,
            nullptr
        );
    }

    TEST_F(constructor_tests, emplacement_constructor_is_constructible) {
        static_assert(
            std::is_constructible_v<struct node<int>, std::in_place_t, int>
        );

        static_assert(
            std::is_constructible_v<
                struct node<double>,
                std::in_place_t,
                double
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<std::string>,
                std::in_place_t,
                std::string
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<struct dummy_type<int>>,
                std::in_place_t,
                int,
                int,
                int
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<struct dummy_type<double>>,
                std::in_place_t,
                double,
                double,
                double
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<struct dummy_type<std::string>>,
                std::in_place_t,
                std::string,
                std::string,
                std::string
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, emplacement_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_constructible_v<
                struct node<int>,
                std::in_place_t,
                int
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<double>,
                std::in_place_t,
                double
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<std::string>,
                std::in_place_t,
                std::string
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<struct dummy_type<int>>,
                std::in_place_t,
                int,
                int,
                int
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<struct dummy_type<double>>,
                std::in_place_t,
                double,
                double,
                double
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<struct dummy_type<std::string>>,
                std::in_place_t,
                std::string,
                std::string,
                std::string
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, emplacement_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_constructible_v<
                struct node<int>,
                std::in_place_t,
                int
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<double>,
                std::in_place_t,
                double
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<std::string>,
                std::in_place_t,
                std::string
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<struct dummy_type<int>>,
                std::in_place_t,
                int,
                int,
                int
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<struct dummy_type<double>>,
                std::in_place_t,
                double,
                double,
                double
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<struct dummy_type<std::string>>,
                std::in_place_t,
                std::string,
                std::string,
                std::string
            >
        );

        SUCCEED();
    }

    TEST_F(
        constructor_tests,
        links_and_const_ref_constructor_is_constructible
    ) {
        static_assert(
            std::is_constructible_v<
                struct node<int>,
                int,
                struct node<int>*,
                struct node<int>*
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<double>,
                double,
                struct node<double>*,
                struct node<double>*
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<std::string>,
                std::string,
                struct node<std::string>*,
                struct node<std::string>*
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, links_and_const_ref_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_constructible_v<
                struct node<int>,
                int,
                struct node<int>*,
                struct node<int>*
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<double>,
                double,
                struct node<double>*,
                struct node<double>*
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<std::string>,
                std::string,
                struct node<std::string>*,
                struct node<std::string>*
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, links_and_const_ref_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_constructible_v<
                struct node<int>,
                int,
                struct node<int>*,
                struct node<int>*
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<double>,
                double,
                struct node<double>*,
                struct node<double>*
            >
        );

        static_assert(
            !std::is_nothrow_constructible_v<
                struct node<std::string>,
                std::string,
                struct node<std::string>*,
                struct node<std::string>*
            >
        );

        SUCCEED();
    }

    TEST_F(
        constructor_tests,
        links_and_emplacement_constructor_is_constructible
    ) {
        static_assert(
            std::is_constructible_v<
                struct node<int>,
                struct node<int>*,
                struct node<int>*,
                std::in_place_t,
                int
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<double>,
                struct node<double>*,
                struct node<double>*,
                std::in_place_t,
                double
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<std::string>,
                struct node<std::string>*,
                struct node<std::string>*,
                std::in_place_t,
                std::string
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<struct dummy_type<int>>,
                struct node<struct dummy_type<int>>*,
                struct node<struct dummy_type<int>>*,
                std::in_place_t,
                int,
                int,
                int
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<struct dummy_type<double>>,
                struct node<struct dummy_type<double>>*,
                struct node<struct dummy_type<double>>*,
                std::in_place_t,
                double,
                double,
                double
            >
        );

        static_assert(
            std::is_constructible_v<
                struct node<struct dummy_type<std::string>>,
                struct node<struct dummy_type<std::string>>*,
                struct node<struct dummy_type<std::string>>*,
                std::in_place_t,
                std::string,
                std::string,
                std::string
            >
        );

        SUCCEED();
    }

    TEST_F(
        constructor_tests,
        links_and_emplacement_constructor_is_not_trivial
    ) {
        static_assert(
            !std::is_trivially_constructible_v<
                struct node<int>,
                struct node<int>*,
                struct node<int>*,
                std::in_place_t,
                int
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<double>,
                struct node<double>*,
                struct node<double>*,
                std::in_place_t,
                double
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<std::string>,
                struct node<std::string>*,
                struct node<std::string>*,
                std::in_place_t,
                std::string
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<struct dummy_type<int>>,
                struct node<struct dummy_type<int>>*,
                struct node<struct dummy_type<int>>*,
                std::in_place_t,
                int,
                int,
                int
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<struct dummy_type<double>>,
                struct node<struct dummy_type<double>>*,
                struct node<struct dummy_type<double>>*,
                std::in_place_t,
                double,
                double,
                double
            >
        );

        static_assert(
            !std::is_trivially_constructible_v<
                struct node<struct dummy_type<std::string>>,
                struct node<struct dummy_type<std::string>>*,
                struct node<struct dummy_type<std::string>>*,
                std::in_place_t,
                std::string,
                std::string,
                std::string
            >
        );

        SUCCEED();
    }

    TEST_F(
        constructor_tests,
        links_and_emplacement_constructor_is_nothrow
    ) {
        static_assert(
            std::is_nothrow_constructible_v<
                struct node<int>,
                struct node<int>*,
                struct node<int>*,
                std::in_place_t,
                int
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<double>,
                struct node<double>*,
                struct node<double>*,
                std::in_place_t,
                double
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<std::string>,
                struct node<std::string>*,
                struct node<std::string>*,
                std::in_place_t,
                std::string
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<struct dummy_type<int>>,
                struct node<struct dummy_type<int>>*,
                struct node<struct dummy_type<int>>*,
                std::in_place_t,
                int,
                int,
                int
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<struct dummy_type<double>>,
                struct node<struct dummy_type<double>>*,
                struct node<struct dummy_type<double>>*,
                std::in_place_t,
                double,
                double,
                double
            >
        );

        static_assert(
            std::is_nothrow_constructible_v<
                struct node<struct dummy_type<std::string>>,
                struct node<struct dummy_type<std::string>>*,
                struct node<struct dummy_type<std::string>>*,
                std::in_place_t,
                std::string,
                std::string,
                std::string
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_is_trivial) {
        static_assert(
            std::is_trivially_copy_constructible_v<struct node<int>>
        );

        static_assert(
           std::is_trivially_copy_constructible_v<struct node<double>>
        );

        static_assert(
           std::is_trivially_copy_constructible_v<struct node<const char*>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_is_nothrow) {
        static_assert(std::is_nothrow_copy_constructible_v<struct node<int>>);

        static_assert(
            std::is_nothrow_copy_constructible_v<struct node<double>>
        );

        static_assert(
            std::is_nothrow_copy_constructible_v<struct node<const char*>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_constructible) {
        static_assert(std::is_move_constructible_v<struct node<int>>);

        static_assert(std::is_move_constructible_v<struct node<double>>);

        static_assert(std::is_move_constructible_v<struct node<std::string>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_move_constructible_v<struct node<int>>
        );

        static_assert(
            !std::is_trivially_move_constructible_v<struct node<double>>
        );

        static_assert(
            !std::is_trivially_move_constructible_v<struct node<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<struct node<int>>);

        static_assert(
            std::is_nothrow_move_constructible_v<struct node<double>>
        );

        static_assert(
            std::is_nothrow_move_constructible_v<struct node<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_steals_resources) {
        struct node<int> src{0, dummy_node, dummy_node};

        // Test before the move
        EXPECT_EQ(src.prev, dummy_node);
        EXPECT_EQ(src.next, dummy_node);

        struct node<int> dst = std::move(src);

        // Test after the move
        EXPECT_EQ(src.prev, nullptr);
        EXPECT_EQ(src.next, nullptr);
        EXPECT_EQ(dst.prev, dummy_node);
        EXPECT_EQ(dst.next, dummy_node);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<struct node<int>>);

        static_assert(std::is_destructible_v<struct node<double>>);

        static_assert(std::is_destructible_v<struct node<std::string>>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<struct node<int>>);

        static_assert(std::is_trivially_destructible_v<struct node<double>>);

        static_assert(
            std::is_trivially_destructible_v<struct node<const char*>>
        );

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<struct node<int>>);

        static_assert(std::is_nothrow_destructible_v<struct node<double>>);

        static_assert(
            std::is_nothrow_destructible_v<struct node<std::string>>
        );

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment_is_assignable) {
        static_assert(std::is_copy_assignable_v<struct node<int>>);

        static_assert(std::is_copy_assignable_v<struct node<double>>);

        static_assert(std::is_copy_assignable_v<struct node<std::string>>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment_is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<struct node<int>>);

        static_assert(
            std::is_trivially_copy_assignable_v<struct node<double>>
        );

        static_assert(
            std::is_trivially_copy_assignable_v<struct node<const char*>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment_is_nothrow) {
        static_assert(std::is_nothrow_copy_assignable_v<struct node<int>>);

        static_assert(std::is_nothrow_copy_assignable_v<struct node<double>>);

        static_assert(
            std::is_nothrow_copy_assignable_v<struct node<const char*>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_assignable) {
        static_assert(std::is_move_assignable_v<struct node<int>>);

        static_assert(std::is_move_assignable_v<struct node<double>>);

        static_assert(std::is_move_assignable_v<struct node<std::string>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_not_trivial) {
        static_assert(!std::is_trivially_move_assignable_v<struct node<int>>);

        static_assert(
            !std::is_trivially_move_assignable_v<struct node<double>>
        );

        static_assert(
            !std::is_trivially_move_assignable_v<struct node<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<struct node<int>>);

        static_assert(std::is_nothrow_move_assignable_v<struct node<double>>);

        static_assert(
            std::is_nothrow_move_assignable_v<struct node<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_steals_resources) {
        struct node<int> src{0, dummy_node, dummy_node};
        struct node<int> dst;

        // Test before move
        EXPECT_EQ(src.prev, dummy_node);
        EXPECT_EQ(src.next, dummy_node);
        EXPECT_EQ(dst.prev, nullptr);
        EXPECT_EQ(dst.next, nullptr);

        dst = std::move(src);

        // Test after move
        EXPECT_EQ(src.prev, nullptr);
        EXPECT_EQ(src.next, nullptr);
        EXPECT_EQ(dst.prev, dummy_node);
        EXPECT_EQ(dst.next, dummy_node);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_handles_self_move) {
        struct node<int> n(0, dummy_node, dummy_node);
        struct node<int>& alias = n;

        n = std::move(alias);

        EXPECT_EQ(n.prev, dummy_node);
        EXPECT_EQ(n.next, dummy_node);
    }

    TEST_F(operator_tests, equals_operator_true_case) {
        static_assert(node<int>{} == node<int>{});

        EXPECT_TRUE(
            node(0, dummy_node, dummy_node) == node(0, dummy_node, dummy_node)
        );
    }

    TEST_F(operator_tests, equals_operator_false_case) {
        EXPECT_FALSE(node<int>{} == node(0, dummy_node, dummy_node));
        EXPECT_FALSE(node(0, dummy_node, dummy_node) == node<int>{});
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_next_true_case) {
        EXPECT_TRUE(node(0, dummy_node, dummy_node).has_next());
    }

    TEST_F(method_tests, has_next_false_case) {
        static_assert(!node{0}.has_next());

        SUCCEED();
    }
} // namespace containers::detail::circular_list::node_testing
