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
#include <containers/b_plus_tree.hpp>

namespace containers::detail::b_plus_tree::const_iterator_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using b_plus_tree::const_iterator;

    namespace {
        // ── Type Aliases ────────────────────────────────────────────────────
        using int_tree = containers::b_plus_tree<int>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, elements_are_const) {
        static_assert(std::bidirectional_iterator<const_iterator<int>>);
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
        --it;

        EXPECT_EQ(it, const_iterator<int>());
        static_assert(std::is_trivially_copyable_v<const_iterator<int>>);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, increment_and_decrement) {
        const int_tree tree{2, 1, 3};
        auto it = tree.begin();

        EXPECT_EQ(*it, 1);
        EXPECT_EQ(*it++, 1);
        EXPECT_EQ(*it, 2);
        EXPECT_EQ(*++it, 3);
        EXPECT_EQ(*it--, 3);
        EXPECT_EQ(*it, 2);
        EXPECT_EQ(*--it, 1);
    }

    TEST_F(operator_tests, stops_at_both_ends) {
        const int_tree tree{2, 1, 3};
        auto first = tree.begin();
        auto last = tree.end();

        EXPECT_EQ(--first, tree.begin());
        EXPECT_EQ(++last, tree.end());

        const int_tree empty;
        auto it = empty.end();

        EXPECT_EQ(--it, empty.end());
        EXPECT_EQ(++it, empty.end());
    }

    TEST_F(operator_tests, arrow) {
        const containers::b_plus_tree<std::string> tree{"abc"};

        EXPECT_EQ(tree.begin()->size(), 3u);
    }

    TEST_F(operator_tests, crosses_leaves) {
        int_tree tree;
        for (int i = 0; i < 1'000; ++i) {
            tree.insert(i);
        }

        auto it = tree.begin();
        for (int i = 0; i < 1'000; ++i) {
            EXPECT_EQ(*it, i);
            EXPECT_EQ(it, tree.find(i));
            ++it;
        }
        EXPECT_EQ(it, tree.end());

        for (int i = 999; i >= 0; --i) {
            --it;
            EXPECT_EQ(*it, i);
            EXPECT_EQ(it, tree.find(i));
        }
        EXPECT_EQ(it, tree.begin());
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        const int_tree tree{1};

        EXPECT_TRUE(tree.begin().has_value());
        EXPECT_EQ(tree.begin().value(), 1);
        EXPECT_EQ(tree.begin().try_value()->get(), 1);
        EXPECT_FALSE(tree.end().has_value());
        EXPECT_FALSE(tree.end().try_value().has_value());
        EXPECT_THROW(std::ignore = tree.end().value(), std::runtime_error);
    }

    TEST_F(method_tests, next) {
        const int_tree tree{1, 2};
        auto it = tree.begin();

        EXPECT_EQ(it.next(), 1);
        EXPECT_EQ(it.try_next()->get(), 2);
        EXPECT_EQ(it, tree.end());
        EXPECT_FALSE(it.try_next().has_value());
        EXPECT_THROW(std::ignore = it.next(), std::runtime_error);
    }
} // namespace containers::detail::b_plus_tree::const_iterator_testing
