// ISO C Includes

// ISO C++ Includes
#include <memory>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "collections/detail/forward_list/iterator.hpp"

namespace collections {
    // ── Using declarations ──────────────────────────────────────────────────
    using detail::forward_list::node_base;

    // ── `class forward_list` Definition ─────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class forward_list {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using iterator = detail::forward_list::iterator<
            value_type,
            allocator_type
        >;

        // ── Methods ─────────────────────────────────────────────────────────
        static constexpr auto construct_iterator(
            node_base* const node
        ) noexcept -> iterator { return iterator{node}; }
    };
} // namespace collections

namespace collections::detail::forward_list::iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::forward_list;

    using detail::forward_list::iterator;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Functions ───────────────────────────────────────────────────────
        template<typename T>
        void expect_equal(const T& value) {
            node<T> first{std::in_place, value};
            node<T> second{std::in_place, value};
            const auto it = forward_list<T>::construct_iterator(&first);

            EXPECT_TRUE(it == forward_list<T>::construct_iterator(&first));
            EXPECT_FALSE(it == forward_list<T>::construct_iterator(&second));
            EXPECT_FALSE(it == iterator<T>{});
        }

        template<typename T>
        void expect_not_equal(const T& lhs, const T& rhs) {
            node<T> first{std::in_place, lhs};
            node<T> second{std::in_place, rhs};
            const auto it = forward_list<T>::construct_iterator(&first);

            EXPECT_TRUE(it == forward_list<T>::construct_iterator(&first));
            EXPECT_FALSE(it == forward_list<T>::construct_iterator(&second));
            EXPECT_FALSE(it == iterator<T>{});
        }

        template<typename T>
        void expect_pre_increments(
            const T& first_value,
            const T& second_value
        ) {
            node<T> first{std::in_place, first_value};
            node<T> second{std::in_place, second_value};
            first.next = &second;

            auto it = forward_list<T>::construct_iterator(&first);
            auto& result = ++it;

            EXPECT_EQ(std::addressof(result), std::addressof(it));
            EXPECT_EQ(*it, second_value);

            // Advance past the last node, then increment end()
            EXPECT_EQ(++it, iterator<T>{});
            EXPECT_EQ(++it, iterator<T>{});
        }

        template<typename T>
        void expect_post_increments(const T& first_value, const T& second_value) {
            node<T> first{std::in_place, first_value};
            node<T> second{std::in_place, second_value};
            first.next = &second;

            auto it = forward_list<T>::construct_iterator(&first);
            const auto previous = it++;

            EXPECT_EQ(*previous, first_value);
            EXPECT_EQ(*it, second_value);

            it++;
            EXPECT_EQ(it, iterator<T>{});
        }

        template<typename T>
        void expect_dereferences(const T& value) {
            node<T> element{std::in_place, value};
            const auto it = forward_list<T>::construct_iterator(&element);

            EXPECT_EQ(std::addressof(*it), std::addressof(element.value));
            EXPECT_EQ(*it, value);
        }

        template<typename T>
        void expect_arrow_points_to_value(const T& value) {
            node<T> element{std::in_place, value};
            const auto it = forward_list<T>::construct_iterator(&element);

            EXPECT_EQ(it.operator->(), std::addressof(element.value));
        }
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_is_constructible) {
        static_assert(std::is_default_constructible_v<iterator<int>>);

        static_assert(std::is_default_constructible_v<iterator<double>>);

        static_assert(std::is_default_constructible_v<iterator<std::string>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_default_constructible_v<iterator<int>>
        );

        static_assert(
            !std::is_trivially_default_constructible_v<iterator<double>>
        );

        static_assert(
            !std::is_trivially_default_constructible_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<iterator<int>>
        );

        static_assert(
            std::is_nothrow_default_constructible_v<iterator<double>>
        );

        static_assert(
            std::is_nothrow_default_constructible_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_is_constructible) {
        static_assert(std::is_copy_constructible_v<iterator<int>>);

        static_assert(std::is_copy_constructible_v<iterator<double>>);

        static_assert(std::is_copy_constructible_v<iterator<std::string>>);

        SUCCEED();
    }

TEST_F(constructor_tests, copy_constructor_is_trivial) {
        static_assert(
            std::is_trivially_copy_constructible_v<iterator<int>>
        );

        static_assert(
            std::is_trivially_copy_constructible_v<iterator<double>>
        );

        static_assert(
            std::is_trivially_copy_constructible_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_copy_constructible_v<iterator<int>>
        );

        static_assert(
            std::is_nothrow_copy_constructible_v<iterator<double>>
        );

        static_assert(
            std::is_nothrow_copy_constructible_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_constructible) {
        static_assert(std::is_move_constructible_v<iterator<int>>);

        static_assert(std::is_move_constructible_v<iterator<double>>);

        static_assert(std::is_move_constructible_v<iterator<std::string>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_trivial) {
        static_assert(
            std::is_trivially_move_constructible_v<iterator<int>>
        );

        static_assert(
            std::is_trivially_move_constructible_v<iterator<double>>
        );

        static_assert(
            std::is_trivially_move_constructible_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_move_constructible_v<iterator<int>>
        );

        static_assert(
            std::is_nothrow_move_constructible_v<iterator<double>>
        );

        static_assert(
            std::is_nothrow_move_constructible_v<iterator<std::string>>
        );

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<iterator<int>>);

        static_assert(std::is_destructible_v<iterator<double>>);

        static_assert(std::is_destructible_v<iterator<std::string>>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<iterator<int>>);

        static_assert(std::is_trivially_destructible_v<iterator<double>>);

        static_assert(std::is_trivially_destructible_v<iterator<std::string>>);

        SUCCEED();
    }

    TEST(destructor_tessts, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<iterator<int>>);

        static_assert(std::is_nothrow_destructible_v<iterator<double>>);

        static_assert(std::is_nothrow_destructible_v<iterator<std::string>>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_operator_is_copy_assignable) {
        static_assert(std::is_copy_assignable_v<iterator<int>>);

        static_assert(std::is_copy_assignable_v<iterator<double>>);

        static_assert(std::is_copy_assignable_v<iterator<std::string>>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_operator_is_trivial) {
        static_assert(
            std::is_trivially_copy_assignable_v<iterator<int>>
        );

        static_assert(
            std::is_trivially_copy_assignable_v<iterator<double>>
        );

        static_assert(
            std::is_trivially_copy_assignable_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignable_is_nothrow) {
        static_assert(
            std::is_nothrow_copy_assignable_v<iterator<int>>
        );

        static_assert(
            std::is_nothrow_copy_assignable_v<iterator<double>>
        );

        static_assert(
            std::is_nothrow_copy_assignable_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_operator_is_move_assignable) {
        static_assert(std::is_move_assignable_v<iterator<int>>);

        static_assert(std::is_move_assignable_v<iterator<double>>);

        static_assert(std::is_move_assignable_v<iterator<std::string>>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_operator_is_trivial) {
        static_assert(
            std::is_trivially_move_assignable_v<iterator<int>>
        );

        static_assert(
            std::is_trivially_move_assignable_v<iterator<double>>
        );

        static_assert(
            std::is_trivially_move_assignable_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, move_operator_is_nothrow) {
        static_assert(
            std::is_nothrow_move_assignable_v<iterator<int>>
        );

        static_assert(
            std::is_nothrow_move_assignable_v<iterator<double>>
        );

        static_assert(
            std::is_nothrow_move_assignable_v<iterator<std::string>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, equals_operator_true_cases) {
        expect_equal<int>(101);

        expect_equal<double>(3.14);

        expect_equal<std::string>(std::string("hello"));
    }

    TEST_F(operator_tests, equals_operator_false_cases) {
        expect_not_equal<int>(101, 102);

        expect_not_equal<double>(3.14, 2.71);

        expect_not_equal<std::string>(
            std::string("hello"),
            std::string("world")
        );
    }

    TEST_F(operator_tests, pre_increment_operator) {
        expect_pre_increments<int>(101, 102);
        expect_pre_increments<double>(3.14, 2.71);
        expect_pre_increments<std::string>("hello", "world");
    }

    TEST_F(operator_tests, post_increment_operator) {
        expect_post_increments<int>(101, 102);
        expect_post_increments<double>(3.14, 2.71);
        expect_post_increments<std::string>("hello", "world");
    }

    TEST_F(operator_tests, deference_operator) {
        expect_dereferences<int>(101);
        expect_dereferences<double>(3.14);
        expect_dereferences<std::string>("hello");
    }

    TEST_F(operator_tests, arrow_operator_points_to_value) {
        expect_arrow_points_to_value<int>(101);
        expect_arrow_points_to_value<double>(3.14);
        expect_arrow_points_to_value<std::string>("hello");
    }

    TEST_F(operator_tests, arrow_operator_accesses_members) {
        node<std::string> element{std::in_place, std::string("hello")};
        const auto it =
            forward_list<std::string>::construct_iterator(&element);

        EXPECT_EQ(it->size(), 5U);
    }

    // ── Method Tests ────────────────────────────────────────────────────────

} // namespace collections::detail::forward_list::iterator_testing