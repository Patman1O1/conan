// ISO C Includes
#include <cstddef>

// ISO C++ Includes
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

namespace containers::detail::hash_table::const_local_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using hash_table::const_local_iterator;

    namespace {
        // ── `struct parity_hash` Definition ─────────────────────────────────
        // Puts odd and even numbers in one bucket each.
        struct parity_hash {
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(const int value) const noexcept -> std::size_t {
                return static_cast<std::size_t>(value % 2);
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using parity_table = containers::hash_table<int, struct parity_hash>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, elements_are_const) {
        static_assert(std::forward_iterator<const_local_iterator<int>>);
        static_assert(
            !std::indirectly_writable<const_local_iterator<int>, int>
        );
        static_assert(
            std::is_same_v<const_local_iterator<int>::pointer, const int*>
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_singular) {
        const_local_iterator<int> it;

        EXPECT_EQ(it, const_local_iterator<int>());
        EXPECT_FALSE(it.has_value());

        // Moving it does nothing.
        ++it;

        EXPECT_EQ(it, const_local_iterator<int>());
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, increment__stays_in_bucket) {
        const parity_table table{1, 2, 3, 4, 5, 6, 7};
        const std::size_t odd = table.bucket(1);
        const std::size_t even = table.bucket(2);

        ASSERT_NE(odd, even);

        int odd_sum = 0;
        for (auto it = table.begin(odd); it != table.end(odd); ++it) {
            odd_sum += *it;
        }
        int even_sum = 0;
        for (auto it = table.begin(even); it != table.end(even); it++) {
            even_sum += *it;
        }

        EXPECT_EQ(odd_sum, 16);
        EXPECT_EQ(even_sum, 12);
    }

    TEST_F(operator_tests, arrow) {
        const containers::hash_table<std::string> table{"abc"};

        EXPECT_EQ(table.begin(table.bucket("abc"))->size(), 3u);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        const parity_table table{1};
        const auto first = table.begin(table.bucket(1));
        const auto last = table.end(table.bucket(1));

        EXPECT_TRUE(first.has_value());
        EXPECT_EQ(first.value(), 1);
        EXPECT_EQ(first.try_value()->get(), 1);
        EXPECT_FALSE(last.has_value());
        EXPECT_FALSE(last.try_value().has_value());
        EXPECT_THROW(std::ignore = last.value(), std::runtime_error);
    }

    TEST_F(method_tests, next) {
        const parity_table table{1, 2, 3};
        auto it = table.begin(table.bucket(1));

        EXPECT_EQ(it.next() + it.try_next()->get(), 4);
        EXPECT_EQ(it, table.end(table.bucket(1)));
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }
} // namespace containers::detail::hash_table::const_local_iterator_testing
