// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <array>
#include <iterator>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/hash_table.hpp>

namespace containers::detail::hash_table::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using hash_table::const_iterator;

    namespace {
        // ── Type Aliases ────────────────────────────────────────────────────
        using int_table = containers::hash_table<int>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, elements_are_const) {
        static_assert(std::forward_iterator<const_iterator<int>>);
        static_assert(!std::indirectly_writable<const_iterator<int>, int>);
        static_assert(
            std::is_same_v<std::iter_reference_t<const_iterator<int>>,
            const int&>
        );
        static_assert(
            std::is_same_v<const_iterator<int>::pointer, const int*>
        );
        static_assert(
            std::is_same_v<
                const_iterator<int>::difference_type,
                std::ptrdiff_t
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_singular) {
        const_iterator<int> it;

        EXPECT_EQ(it, const_iterator<int>());
        EXPECT_FALSE(it.has_value());

        // Moving it does nothing.
        ++it;

        EXPECT_EQ(it, const_iterator<int>());
        static_assert(std::is_trivially_copyable_v<const_iterator<int>>);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, increment) {
        const int_table table{2, 1, 3};
        auto it = table.begin();
        const int first = *it;
        const int second = *++it;

        EXPECT_EQ(*it++, second);

        const int third = *it;

        EXPECT_EQ(++it, table.end());
        EXPECT_THAT(
            (std::array{first, second, third}),
            ::testing::UnorderedElementsAre(1, 2, 3)
        );
    }

    TEST_F(operator_tests, stops_at_end) {
        const int_table table{2, 1, 3};
        auto last = table.end();

        EXPECT_EQ(++last, table.end());

        const int_table empty;

        EXPECT_EQ(empty.begin(), empty.end());
    }

    TEST_F(operator_tests, arrow) {
        const containers::hash_table<std::string> table{"abc"};

        EXPECT_EQ(table.begin()->size(), 3u);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        const int_table table{1};

        EXPECT_TRUE(table.begin().has_value());
        EXPECT_EQ(table.begin().value(), 1);
        EXPECT_EQ(table.begin().try_value()->get(), 1);
        EXPECT_FALSE(table.end().has_value());
        EXPECT_FALSE(table.end().try_value().has_value());
        EXPECT_THROW(std::ignore = table.end().value(), std::runtime_error);
    }

    TEST_F(method_tests, next) {
        const int_table table{1, 2};
        auto it = table.begin();

        EXPECT_EQ(it.next() + it.try_next()->get(), 3);
        EXPECT_EQ(it, table.end());
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }
} // namespace containers::detail::hash_table::const_iterator_testing
