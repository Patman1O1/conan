// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <compare>
#include <initializer_list>
#include <iterator>
#include <type_traits>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/circular_vector.hpp"
#include "containers/detail/circular_vector/iterator.hpp"

namespace containers::detail::circular_vector::iterator_testing {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class concept_tests : public ::testing::Test {};

        // ── Type Aliases ────────────────────────────────────────────────────
        using vector = ::containers::circular_vector<int>;

        using mutable_iterator = iterator<int, false>;

        using constant_iterator = iterator<int, true>;

        // ── Functions ───────────────────────────────────────────────────────
        // 1, 2, 3, with 1 in the last slot and the others wrapped.
        [[nodiscard]]
        constexpr auto wrapped() -> vector {
            vector vec;
            vec.reserve(4);
            vec.append_range(std::initializer_list<int>{2, 3});
            vec.push_front(1);
            return vec;
        }
    } // namespace

    // ── Concept Tests ───────────────────────────────────────────────────────
    TEST_F(concept_tests, is_random_access_only) {
        static_assert(std::is_same_v<vector::iterator, mutable_iterator>);
        static_assert(
            std::is_same_v<vector::const_iterator, constant_iterator>
        );
        static_assert(std::random_access_iterator<mutable_iterator>);
        static_assert(std::random_access_iterator<constant_iterator>);
        static_assert(!std::contiguous_iterator<mutable_iterator>);

        SUCCEED();
    }

    TEST_F(concept_tests, is_writable_unless_const) {
        static_assert(std::indirectly_writable<mutable_iterator, int>);
        static_assert(!std::indirectly_writable<constant_iterator, int>);

        SUCCEED();
    }

    TEST_F(concept_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<mutable_iterator>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_iterators_compare_equal) {
        static_assert(mutable_iterator() == mutable_iterator());

        SUCCEED();
    }

    TEST_F(constructor_tests, converts_to_const_only) {
        static_assert(
            std::is_nothrow_convertible_v<mutable_iterator, constant_iterator>
        );
        static_assert(
            !std::is_convertible_v<constant_iterator, mutable_iterator>
        );

        vector vec = wrapped();
        const constant_iterator it = vec.begin() + 1;

        EXPECT_EQ(*it, 2);
        EXPECT_TRUE(vec.begin() < it);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, dereference_wraps) {
        vector vec = wrapped();
        const mutable_iterator it = vec.begin();

        EXPECT_EQ(*it, 1);
        EXPECT_EQ(it[1], 2);
        EXPECT_EQ(&it[1], &it[0] - 3);
        EXPECT_EQ(it.operator->(), &vec.front());
    }

    TEST_F(operator_tests, increment_and_decrement) {
        vector vec = wrapped();
        mutable_iterator it = vec.begin();

        EXPECT_EQ(*it++, 1);
        EXPECT_EQ(*++it, 3);
        EXPECT_EQ(*it--, 3);
        EXPECT_EQ(*--it, 1);
    }

    TEST_F(operator_tests, arithmetic) {
        static_assert([] {
            vector vec = wrapped();
            mutable_iterator it = vec.begin();
            it += 2;
            const bool moved = *it == 3 && *(it - 1) == 2;
            it -= 2;
            return moved && *(1 + it) == 2 && *(it + 2) == 3 &&
                   vec.end() - it == 3;
        }());

        SUCCEED();
    }

    TEST_F(operator_tests, ordering) {
        vector vec = wrapped();

        EXPECT_LT(vec.begin(), vec.end());
        EXPECT_EQ(vec.begin() + 3, vec.end());
        EXPECT_EQ(vec.begin() <=> vec.begin(), std::strong_ordering::equal);
    }
} // namespace containers::detail::circular_vector::iterator_testing
