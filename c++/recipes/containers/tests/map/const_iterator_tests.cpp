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

namespace containers::detail::map::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using map::const_iterator;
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
    TEST_F(type_alias_tests, elements_are_const) {
        using iterator_type = const_iterator<element>;

        static_assert(std::bidirectional_iterator<iterator_type>);
        static_assert(
            std::is_same_v<
                std::iter_reference_t<iterator_type>,
                const element&
            >
        );
        static_assert(std::is_same_v<iterator_type::pointer, const element*>);
        static_assert(
            std::is_same_v<iterator_type::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_singular) {
        const_iterator<element> it;

        EXPECT_EQ(it, const_iterator<element>());
        EXPECT_FALSE(it.has_value());

        // Moving it does nothing.
        ++it;
        --it;

        EXPECT_EQ(it, const_iterator<element>());
        static_assert(std::is_trivially_copyable_v<const_iterator<element>>);
    }

    TEST_F(constructor_tests, conversion_from_iterator) {
        int_map values{{1, 10}};
        const int_map::const_iterator it = values.begin();

        EXPECT_EQ(it, values.begin());
        EXPECT_EQ(values.end(), values.cend());
        EXPECT_EQ(it->second, 10);
        static_assert(
            !std::is_convertible_v<const_iterator<element>, iterator<element>>
        );
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, increment_and_decrement) {
        const int_map values{{2, 20}, {1, 10}, {3, 30}};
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
        const int_map values{{2, 20}, {1, 10}, {3, 30}};
        auto first = values.begin();
        auto last = values.end();

        EXPECT_EQ(--first, values.begin());
        EXPECT_EQ(++last, values.end());

        const int_map empty;
        auto it = empty.end();

        EXPECT_EQ(--it, empty.end());
        EXPECT_EQ(++it, empty.end());
    }

    TEST_F(operator_tests, arrow) {
        const containers::map<int, std::string> values{{1, "abc"}};

        EXPECT_EQ(values.begin()->second.size(), 3u);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        const int_map values{{1, 10}};

        EXPECT_TRUE(values.begin().has_value());
        EXPECT_EQ(values.begin().value(), element(1, 10));
        EXPECT_EQ(values.begin().try_value()->get(), element(1, 10));
        EXPECT_FALSE(values.end().has_value());
        EXPECT_FALSE(values.end().try_value().has_value());
        EXPECT_THROW(std::ignore = values.end().value(), std::runtime_error);
    }

    TEST_F(method_tests, next) {
        const int_map values{{1, 10}, {2, 20}};
        auto it = values.begin();

        EXPECT_EQ(it.next(), element(1, 10));
        EXPECT_EQ(it.try_next()->get(), element(2, 20));
        EXPECT_EQ(it, values.end());
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }
} // namespace containers::detail::map::const_iterator_testing
