// ISO C Includes

// ISO C++ Includes
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/circular_list/const_iterator.hpp"
#include "containers/detail/circular_list/node.hpp"
#include "containers/detail/circular_list/node_base.hpp"
#include "containers/detail/circular_list/sentinel.hpp"

namespace containers {
    // ── Using declarations ──────────────────────────────────────────────────
    using detail::circular_list::node_base;

    // ── `class circular_list` Definition ────────────────────────────────────
    template<typename T, typename Allocator = std::allocator<T>>
    class circular_list {
    public:
        // ── Type Aliases ────────────────────────────────────────────────────
        using value_type = T;

        using allocator_type = Allocator;

        using iterator = detail::circular_list::iterator<
            value_type,
            allocator_type
        >;

        using const_iterator = detail::circular_list::const_iterator<
            value_type,
            allocator_type
        >;

        // ── Methods ─────────────────────────────────────────────────────────
        static constexpr auto construct_iterator(
            node_base* const node
        ) noexcept -> iterator { return iterator{node}; }

        static constexpr auto construct_const_iterator(
            node_base* const node
        ) noexcept -> const_iterator { return const_iterator{node}; }
    };
} // namespace containers

namespace containers::detail::circular_list::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::circular_list;

    using detail::circular_list::const_iterator;

    using detail::circular_list::iterator;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Functions ───────────────────────────────────────────────────────
        template<typename T>
        void expect_converts_from_iterator(const T& value) {
            node<T> element{std::in_place, value};
            struct sentinel ring;
            element.next = &ring;
            const auto it = circular_list<T>::construct_iterator(&element);
            const const_iterator<T> converted = it;

            EXPECT_EQ(
                std::addressof(*converted),
                std::addressof(element.value)
            );
            EXPECT_TRUE(converted == it);
            EXPECT_TRUE(it == converted);

            const const_iterator<T> end = iterator<T>{};
            EXPECT_TRUE(end == const_iterator<T>{});
        }

        template<typename T>
        void expect_equal(const T& value) {
            node<T> element{std::in_place, value};
            struct sentinel ring;
            element.next = &ring;
            const auto it =
                circular_list<T>::construct_const_iterator(&element);

            EXPECT_TRUE(
                it == circular_list<T>::construct_const_iterator(&element)
            );
        }

        template<typename T>
        void expect_not_equal(const T& lhs, const T& rhs) {
            node<T> first{std::in_place, lhs};
            node<T> second{std::in_place, rhs};
            const auto it = circular_list<T>::construct_const_iterator(&first);

            EXPECT_FALSE(
                it == circular_list<T>::construct_const_iterator(&second)
            );
            EXPECT_FALSE(it == const_iterator<T>{});
        }

        template<typename T>
        void expect_pre_increments(
            const T& first_value,
            const T& second_value
        ) {
            node<T> first{std::in_place, first_value};
            node<T> second{std::in_place, second_value};
            struct sentinel ring;
            ring.head = &first;
            ring.prev = &second;
            first.prev = &ring;
            first.next = &second;
            second.prev = &first;
            second.next = &ring;

            auto it = circular_list<T>::construct_const_iterator(&first);
            const auto end = circular_list<T>::construct_const_iterator(&ring);
            auto& result = ++it;

            EXPECT_EQ(std::addressof(result), std::addressof(it));
            EXPECT_EQ(*it, second_value);

            // Reach the end, then go around to the first
            EXPECT_EQ(++it, end);
            EXPECT_EQ(
                ++it,
                circular_list<T>::construct_const_iterator(&first)
            );

            // An iterator into no list stays where it is
            const_iterator<T> none;
            EXPECT_EQ(++none, const_iterator<T>{});
        }

        template<typename T>
        void expect_post_increments(
            const T& first_value,
            const T& second_value
        ) {
            node<T> first{std::in_place, first_value};
            node<T> second{std::in_place, second_value};
            struct sentinel ring;
            ring.head = &first;
            ring.prev = &second;
            first.prev = &ring;
            first.next = &second;
            second.prev = &first;
            second.next = &ring;

            auto it = circular_list<T>::construct_const_iterator(&first);
            const auto end = circular_list<T>::construct_const_iterator(&ring);
            const auto previous = it++;

            EXPECT_EQ(*previous, first_value);
            EXPECT_EQ(*it, second_value);

            it++;
            EXPECT_EQ(it, end);
        }

        template<typename T>
        void expect_decrements(const T& first_value, const T& second_value) {
            node<T> first{std::in_place, first_value};
            node<T> second{std::in_place, second_value};
            struct sentinel ring;
            ring.head = &first;
            ring.prev = &second;
            first.prev = &ring;
            first.next = &second;
            second.prev = &first;
            second.next = &ring;

            auto it = circular_list<T>::construct_const_iterator(&ring);
            auto& result = --it;

            EXPECT_EQ(std::addressof(result), std::addressof(it));
            EXPECT_EQ(*it, second_value);

            const auto previous = it--;

            EXPECT_EQ(*previous, second_value);
            EXPECT_EQ(*it, first_value);

            // Before the first comes the end, and before that the last
            EXPECT_EQ(
                --it,
                circular_list<T>::construct_const_iterator(&ring)
            );
            EXPECT_EQ(
                --it,
                circular_list<T>::construct_const_iterator(&second)
            );

            // An iterator into no list stays where it is
            const_iterator<T> none;
            EXPECT_EQ(--none, const_iterator<T>{});
        }

        template<typename T>
        void expect_dereferences(const T& value) {
            node<T> element{std::in_place, value};
            struct sentinel ring;
            element.next = &ring;
            const auto it =
                circular_list<T>::construct_const_iterator(&element);

            EXPECT_EQ(std::addressof(*it), std::addressof(element.value));
            EXPECT_EQ(*it, value);
        }

        template<typename T>
        void expect_arrow_points_to_value(const T& value) {
            node<T> element{std::in_place, value};
            struct sentinel ring;
            element.next = &ring;
            const auto it =
                circular_list<T>::construct_const_iterator(&element);

            EXPECT_EQ(it.operator->(), std::addressof(element.value));
        }

        template<typename T>
        void expect_has_value(const T& value) {
            node<T> element{std::in_place, value};
            struct sentinel ring;
            element.next = &ring;
            const auto it =
                circular_list<T>::construct_const_iterator(&element);

            EXPECT_TRUE(it.has_value());
            EXPECT_FALSE(const_iterator<T>{}.has_value());
        }

        template<typename T>
        void expect_value(const T& value) {
            node<T> element{std::in_place, value};
            struct sentinel ring;
            element.next = &ring;
            const auto it =
                circular_list<T>::construct_const_iterator(&element);

            EXPECT_EQ(
                std::addressof(it.value()),
                std::addressof(element.value)
            );
            EXPECT_EQ(it.value(), value);
        }

        template<typename T>
        void expect_try_value(const T& value) {
            node<T> element{std::in_place, value};
            struct sentinel ring;
            element.next = &ring;
            const auto it =
                circular_list<T>::construct_const_iterator(&element);
            const auto result = it.try_value();

            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(
                std::addressof(result->get()),
                std::addressof(element.value)
            );
            EXPECT_EQ(result->get(), value);
        }

        template<typename T>
        void expect_next(const T& first_value, const T& second_value) {
            node<T> first{std::in_place, first_value};
            node<T> second{std::in_place, second_value};
            struct sentinel ring;
            ring.head = &first;
            ring.prev = &second;
            first.prev = &ring;
            first.next = &second;
            second.prev = &first;
            second.next = &ring;

            auto it = circular_list<T>::construct_const_iterator(&first);
            const auto end = circular_list<T>::construct_const_iterator(&ring);

            EXPECT_EQ(std::addressof(it.next()), std::addressof(first.value));
            EXPECT_EQ(std::addressof(it.next()), std::addressof(second.value));
            EXPECT_EQ(it, end);
        }

        template<typename T>
        void expect_try_next(const T& first_value, const T& second_value) {
            node<T> first{std::in_place, first_value};
            node<T> second{std::in_place, second_value};
            struct sentinel ring;
            ring.head = &first;
            ring.prev = &second;
            first.prev = &ring;
            first.next = &second;
            second.prev = &first;
            second.next = &ring;

            auto it = circular_list<T>::construct_const_iterator(&first);
            const auto end = circular_list<T>::construct_const_iterator(&ring);

            const auto first_result = it.try_next();
            ASSERT_TRUE(first_result.has_value());
            EXPECT_EQ(
                std::addressof(first_result->get()),
                std::addressof(first.value)
            );

            const auto second_result = it.try_next();
            ASSERT_TRUE(second_result.has_value());
            EXPECT_EQ(
                std::addressof(second_result->get()),
                std::addressof(second.value)
            );

            EXPECT_EQ(it, end);
            EXPECT_FALSE(it.try_next().has_value());
            EXPECT_EQ(
                it,
                circular_list<T>::construct_const_iterator(&first)
            );
        }
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, satisfies_bidirectional_iterator) {
        static_assert(std::bidirectional_iterator<const_iterator<int>>);
        static_assert(std::bidirectional_iterator<const_iterator<double>>);
        static_assert(
            std::bidirectional_iterator<const_iterator<std::string>>
        );
    }

    TEST_F(constructor_tests, default_constructor_is_not_trivial) {
        static_assert(
            !std::is_trivially_default_constructible_v<const_iterator<int>>
        );
        static_assert(
            !std::is_trivially_default_constructible_v<const_iterator<double>>
        );
        static_assert(
            !std::is_trivially_default_constructible_v<
                const_iterator<std::string>
            >
        );
    }

    TEST_F(constructor_tests, default_constructor_is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<const_iterator<int>>
        );
        static_assert(
            std::is_nothrow_default_constructible_v<const_iterator<double>>
        );
        static_assert(
            std::is_nothrow_default_constructible_v<
                const_iterator<std::string>
            >
        );
    }

    TEST_F(constructor_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<const_iterator<int>>);
        static_assert(std::is_trivially_copyable_v<const_iterator<double>>);
        static_assert(
            std::is_trivially_copyable_v<const_iterator<std::string>>
        );
    }

    TEST_F(constructor_tests, iterator_conversion_is_one_way) {
        static_assert(
            std::is_nothrow_convertible_v<iterator<int>, const_iterator<int>>
        );
        static_assert(
            !std::is_constructible_v<iterator<int>, const_iterator<int>>
        );
    }

    TEST_F(constructor_tests, iterator_conversion_preserves_position) {
        expect_converts_from_iterator<int>(101);
        expect_converts_from_iterator<double>(3.14);
        expect_converts_from_iterator<std::string>("hello");
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<const_iterator<int>>);
        static_assert(
            std::is_trivially_destructible_v<const_iterator<double>>
        );
        static_assert(
            std::is_trivially_destructible_v<const_iterator<std::string>>
        );
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<const_iterator<int>>);
        static_assert(std::is_nothrow_destructible_v<const_iterator<double>>);
        static_assert(
            std::is_nothrow_destructible_v<const_iterator<std::string>>
        );
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, dereference_is_read_only) {
        static_assert(std::is_same_v<
            decltype(*std::declval<const_iterator<int>>()),
            const int&
        >);
        static_assert(std::is_same_v<
            decltype(*std::declval<const_iterator<double>>()),
            const double&
        >);
        static_assert(std::is_same_v<
            decltype(*std::declval<const_iterator<std::string>>()),
            const std::string&
        >);
    }

    TEST_F(operator_tests, equals_operator_true_cases) {
        expect_equal<int>(101);
        expect_equal<double>(3.14);
        expect_equal<std::string>("hello");
    }

    TEST_F(operator_tests, equals_operator_false_cases) {
        expect_not_equal<int>(101, 102);
        expect_not_equal<double>(3.14, 2.71);
        expect_not_equal<std::string>("hello", "world");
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

    TEST_F(operator_tests, decrement_operators) {
        expect_decrements<int>(101, 102);
        expect_decrements<double>(3.14, 2.71);
        expect_decrements<std::string>("hello", "world");
    }

    TEST_F(operator_tests, dereference_operator) {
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
        struct sentinel ring;
        element.next = &ring;
        const auto it =
            circular_list<std::string>::construct_const_iterator(&element);

        EXPECT_EQ(it->size(), 5U);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, has_value_end_of_list) {
        // The end of a list has a node, but no value
        struct sentinel ring;
        auto end = circular_list<int>::construct_const_iterator(&ring);

        EXPECT_FALSE(end.has_value());
        EXPECT_FALSE(end.try_value().has_value());
        EXPECT_FALSE(end.try_next().has_value());
        EXPECT_THROW(static_cast<void>(end.value()), std::runtime_error);
        EXPECT_THROW(static_cast<void>(end.next()), std::runtime_error);
    }

    TEST_F(method_tests, has_value) {
        expect_has_value<int>(101);
        expect_has_value<double>(3.14);
        expect_has_value<std::string>("hello");
    }

    TEST_F(method_tests, value_non_end_iterators) {
        expect_value<int>(101);
        expect_value<double>(3.14);
        expect_value<std::string>("hello");
    }

    TEST_F(method_tests, value_end_iterators) {
        EXPECT_THROW(
            static_cast<void>(const_iterator<int>{}.value()),
            std::runtime_error
        );
        EXPECT_THROW(
            static_cast<void>(const_iterator<double>{}.value()),
            std::runtime_error
        );
        EXPECT_THROW(
            static_cast<void>(const_iterator<std::string>{}.value()),
            std::runtime_error
        );
    }

    TEST_F(method_tests, try_value_non_end_iterators) {
        expect_try_value<int>(101);
        expect_try_value<double>(3.14);
        expect_try_value<std::string>("hello");
    }

    TEST_F(method_tests, try_value_end_iterators) {
        EXPECT_FALSE(const_iterator<int>{}.try_value().has_value());
        EXPECT_FALSE(const_iterator<double>{}.try_value().has_value());
        EXPECT_FALSE(const_iterator<std::string>{}.try_value().has_value());
    }

    TEST_F(method_tests, next_non_end_iterators) {
        expect_next<int>(101, 102);
        expect_next<double>(3.14, 2.71);
        expect_next<std::string>("hello", "world");
    }

    TEST_F(method_tests, next_end_iterators) {
        const_iterator<int> int_end;
        const_iterator<double> double_end;
        const_iterator<std::string> string_end;

        EXPECT_THROW(static_cast<void>(int_end.next()), std::runtime_error);
        EXPECT_THROW(static_cast<void>(double_end.next()), std::runtime_error);
        EXPECT_THROW(static_cast<void>(string_end.next()), std::runtime_error);
    }

    TEST_F(method_tests, try_next) {
        expect_try_next<int>(101, 102);
        expect_try_next<double>(3.14, 2.71);
        expect_try_next<std::string>("hello", "world");
    }
} // namespace containers::detail::circular_list::const_iterator_testing
