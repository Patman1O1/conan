// ISO C Includes

// ISO C++ Includes
#include <iterator>
#include <memory>
#include <stdexcept>
#include <tuple>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/intrusive_forward_list.hpp"

namespace containers::detail::intrusive_forward_list::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_forward_list_hook;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public intrusive_forward_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr item(const int value) noexcept : value(value) {}
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_list = containers::intrusive_forward_list<item>;

        using item_iterator = item_list::const_iterator;
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<item_iterator::value_type, item>);
        static_assert(std::is_same_v<item_iterator::reference, const item&>);
        static_assert(std::is_same_v<item_iterator::pointer, const item*>);
        static_assert(std::forward_iterator<item_iterator>);
        static_assert(std::is_nothrow_copy_constructible_v<item_iterator>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_end) {
        item_list list;

        EXPECT_EQ(item_iterator(), item_iterator());
        EXPECT_EQ(item_iterator(), list.cend());
    }

    TEST_F(constructor_tests, converts_from_iterator_only) {
        static_assert(
            std::is_convertible_v<item_list::iterator, item_iterator>
        );
        static_assert(
            !std::is_convertible_v<item_iterator, item_list::iterator>
        );

        struct item only(1);
        item_list list;
        list.push_front(only);
        EXPECT_EQ(item_iterator(list.begin()), list.cbegin());
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, equal__compares_positions) {
        struct item first(1);
        struct item second(1);
        item_list list;
        list.push_front(second);
        list.push_front(first);

        const item_iterator it = list.begin();
        EXPECT_TRUE(it == item_iterator(list.begin()));
        EXPECT_FALSE(it == std::next(it));
        EXPECT_FALSE(it == item_iterator());
    }

    TEST_F(operator_tests, pre_increment) {
        struct item first(1);
        struct item second(2);
        item_list list;
        list.push_front(second);
        list.push_front(first);

        item_iterator it = list.before_begin();
        auto& result = ++it;
        EXPECT_EQ(std::addressof(result), std::addressof(it));
        EXPECT_EQ(std::addressof(*it), &first);
        EXPECT_EQ(std::addressof(*++it), &second);
        EXPECT_EQ(++it, item_iterator());

        // The end stays where it is
        EXPECT_EQ(++it, item_iterator());
    }

    TEST_F(operator_tests, post_increment) {
        struct item first(1);
        struct item second(2);
        item_list list;
        list.push_front(second);
        list.push_front(first);

        item_iterator it = list.begin();
        EXPECT_EQ(std::addressof(*it++), &first);
        EXPECT_EQ(std::addressof(*it), &second);
    }

    TEST_F(operator_tests, dereference_and_arrow) {
        struct item only(4);
        item_list list;
        list.push_front(only);

        const item_iterator it = list.begin();
        EXPECT_EQ(std::addressof(*it), &only);
        EXPECT_EQ(it->value, 4);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        struct item only(4);
        item_list list;
        list.push_front(only);

        const item_iterator it = list.begin();
        EXPECT_TRUE(it.has_value());
        EXPECT_EQ(std::addressof(it.value()), &only);
        EXPECT_EQ(std::addressof(it.try_value()->get()), &only);
    }

    TEST_F(method_tests, value__end) {
        const item_iterator it;

        EXPECT_FALSE(it.has_value());
        EXPECT_THROW(std::ignore = it.value(), std::runtime_error);
        EXPECT_FALSE(it.try_value().has_value());
    }

    TEST_F(method_tests, next) {
        struct item first(1);
        struct item second(2);
        item_list list;
        list.push_front(second);
        list.push_front(first);

        item_iterator it = list.begin();
        EXPECT_EQ(std::addressof(it.next()), &first);
        EXPECT_EQ(std::addressof(it.try_next()->get()), &second);
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }
} // namespace containers::detail::intrusive_forward_list::const_iterator_testing
