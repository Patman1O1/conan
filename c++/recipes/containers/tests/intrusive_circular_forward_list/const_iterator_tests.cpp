// ISO C Includes

// ISO C++ Includes
#include <concepts>
#include <functional>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/intrusive_circular_forward_list.hpp"
#include "containers/detail/intrusive_circular_forward_list/const_iterator.hpp"

namespace containers::detail::intrusive_circular_forward_list::const_iterator_testing {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        struct item :
            public containers::intrusive_circular_forward_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr item(const int value) noexcept : value(value) {}
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using list_type = containers::intrusive_circular_forward_list<item>;

        using const_iterator =
            intrusive_circular_forward_list::const_iterator<item>;
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_refers_to_nothing) {
        static_assert(std::is_nothrow_default_constructible_v<const_iterator>);

        EXPECT_EQ(const_iterator(), const_iterator());
        EXPECT_FALSE(const_iterator().has_value());
    }

    TEST_F(constructor_tests, copy_and_move_are_trivial) {
        static_assert(std::is_trivially_copy_constructible_v<const_iterator>);

        static_assert(std::is_trivially_move_constructible_v<const_iterator>);

        SUCCEED();
    }

    TEST_F(constructor_tests, converts_from_iterator) {
        struct item only(1);
        list_type list;
        list.push_back(only);

        const const_iterator converted = list.begin();

        EXPECT_EQ(converted, list.cbegin());
        EXPECT_EQ(list.begin(), converted);
        static_assert(
            !std::is_convertible_v<const_iterator, list_type::iterator>
        );
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<const_iterator>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, is_forward_iterator) {
        static_assert(std::forward_iterator<const_iterator>);

        static_assert(!std::bidirectional_iterator<const_iterator>);

        static_assert(
            std::same_as<std::iter_reference_t<const_iterator>, const item&>
        );

        static_assert(std::is_trivially_copy_assignable_v<const_iterator>);

        SUCCEED();
    }

    TEST_F(operator_tests, increments_go_around) {
        struct item first(1);
        struct item second(2);
        list_type list;
        list.push_back(first);
        list.push_back(second);
        const_iterator it = std::as_const(list).begin();

        EXPECT_EQ(std::addressof(++it), std::addressof(it));
        EXPECT_EQ(&*it, &second);
        EXPECT_EQ(&*it++, &second);
        EXPECT_EQ(it, std::as_const(list).end());
        EXPECT_EQ(++it, std::as_const(list).begin());

        // An iterator into no list stays where it is
        const_iterator none;

        EXPECT_EQ(++none, const_iterator());
    }

    TEST_F(operator_tests, dereferences_to_element_itself) {
        struct item only(1);
        list_type list;
        list.push_back(only);
        const const_iterator it = std::as_const(list).begin();

        EXPECT_EQ(&*it, &only);
        EXPECT_EQ(it.operator->(), &only);
        EXPECT_EQ(it->value, 1);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        struct item only(1);
        list_type list;
        list.push_back(only);

        EXPECT_TRUE(std::as_const(list).begin().has_value());
        EXPECT_EQ(&std::as_const(list).begin().value(), &only);
        EXPECT_EQ(&std::as_const(list).begin().try_value()->get(), &only);

        const const_iterator end = std::as_const(list).end();

        EXPECT_FALSE(end.has_value());
        EXPECT_THROW(static_cast<void>(end.value()), std::runtime_error);
        EXPECT_FALSE(end.try_value().has_value());
    }

    TEST_F(method_tests, next) {
        struct item only(1);
        list_type list;
        list.push_back(only);
        const_iterator it = std::as_const(list).begin();

        EXPECT_EQ(&it.next(), &only);
        EXPECT_EQ(it, std::as_const(list).end());
        EXPECT_THROW(static_cast<void>(it.next()), std::runtime_error);
        EXPECT_EQ(it, std::as_const(list).end());
    }

    TEST_F(method_tests, try_next__marks_each_lap) {
        struct item only(1);
        list_type list;
        list.push_back(only);
        const_iterator it = std::as_const(list).begin();

        EXPECT_EQ(&it.try_next()->get(), &only);
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_EQ(&it.try_next()->get(), &only);
    }
} // namespace containers::detail::intrusive_circular_forward_list::const_iterator_testing
