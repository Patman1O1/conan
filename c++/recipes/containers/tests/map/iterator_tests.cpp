// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <iterator>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/map.hpp>

namespace containers::detail::map::iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using map::iterator;

    namespace {
        // ── Type Aliases ────────────────────────────────────────────────────
        using element = std::pair<const int, int>;

        using int_map = containers::map<int, int>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, only_keys_are_const) {
        using iterator_type = iterator<element>;

        static_assert(std::bidirectional_iterator<iterator_type>);
        static_assert(
            std::is_same_v<std::iter_reference_t<iterator_type>, element&>
        );
        static_assert(std::is_same_v<iterator_type::pointer, element*>);
        static_assert(
            std::is_same_v<iterator_type::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_singular) {
        iterator<element> it;

        EXPECT_EQ(it, iterator<element>());
        EXPECT_FALSE(it.has_value());

        // Moving it does nothing.
        ++it;
        --it;

        EXPECT_EQ(it, iterator<element>());
        static_assert(std::is_trivially_copyable_v<iterator<element>>);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, increment_and_decrement) {
        int_map values{{2, 20}, {1, 10}, {3, 30}};
        auto it = values.begin();

        EXPECT_EQ(*it, element(1, 10));
        EXPECT_EQ(*it++, element(1, 10));
        EXPECT_EQ(*it, element(2, 20));
        EXPECT_EQ(*++it, element(3, 30));
        EXPECT_EQ(*it--, element(3, 30));
        EXPECT_EQ(*it, element(2, 20));
        EXPECT_EQ(*--it, element(1, 10));
    }

    TEST_F(operator_tests, stops_at_both_ends) {
        int_map values{{2, 20}, {1, 10}, {3, 30}};
        auto first = values.begin();
        auto last = values.end();

        EXPECT_EQ(--first, values.begin());
        EXPECT_EQ(++last, values.end());

        int_map empty;
        auto it = empty.end();

        EXPECT_EQ(--it, empty.end());
        EXPECT_EQ(++it, empty.end());
    }

    TEST_F(operator_tests, arrow) {
        containers::map<int, std::string> values{{1, "abc"}};

        EXPECT_EQ(values.begin()->second.size(), 3u);
    }

    TEST_F(operator_tests, dereference__changes_mapped_value) {
        int_map values{{1, 10}};

        values.begin()->second = 11;
        (*values.begin()).second += 1;

        EXPECT_EQ(values.at(1), 12);
        static_assert(
            !std::is_assignable_v<decltype((values.begin()->first)), int>
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        int_map values{{1, 10}};

        EXPECT_TRUE(values.begin().has_value());
        EXPECT_EQ(values.begin().value(), element(1, 10));
        EXPECT_EQ(values.begin().try_value()->get(), element(1, 10));
        EXPECT_FALSE(values.end().has_value());
        EXPECT_FALSE(values.end().try_value().has_value());
        EXPECT_THROW(std::ignore = values.end().value(), std::runtime_error);
    }

    TEST_F(method_tests, next) {
        int_map values{{1, 10}, {2, 20}};
        auto it = values.begin();

        EXPECT_EQ(it.next(), element(1, 10));
        EXPECT_EQ(it.try_next()->get(), element(2, 20));
        EXPECT_EQ(it, values.end());
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }
} // namespace containers::detail::map::iterator_testing
