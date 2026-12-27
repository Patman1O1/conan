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
#include "containers/deque.hpp"
#include "containers/detail/deque/iterator.hpp"

namespace containers::detail::deque::iterator_testing {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class concept_tests : public ::testing::Test {};

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_deque = ::containers::deque<int>;

        using mutable_iterator = iterator<int, int*, false>;

        using constant_iterator = iterator<int, int*, true>;

        // ── Functions ───────────────────────────────────────────────────────
        // 1, 2, 3, with 1 at the end of a block and the others in the next.
        [[nodiscard]]
        constexpr auto across_blocks() -> int_deque {
            int_deque deq{2, 3};
            deq.push_front(1);
            return deq;
        }
    } // namespace

    // ── Concept Tests ───────────────────────────────────────────────────────
    TEST_F(concept_tests, is_random_access_only) {
        static_assert(std::is_same_v<int_deque::iterator, mutable_iterator>);
        static_assert(
            std::is_same_v<int_deque::const_iterator, constant_iterator>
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

        int_deque deq = across_blocks();
        const constant_iterator it = deq.begin() + 1;

        EXPECT_EQ(*it, 2);
        EXPECT_TRUE(deq.begin() < it);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, dereference_crosses_blocks) {
        int_deque deq = across_blocks();
        const mutable_iterator it = deq.begin();

        EXPECT_EQ(*it, 1);
        EXPECT_EQ(it[1], 2);
        EXPECT_EQ((it + 2)[-1], 2);
        EXPECT_EQ(it.operator->(), &deq.front());
    }

    TEST_F(operator_tests, increment_and_decrement) {
        int_deque deq = across_blocks();
        mutable_iterator it = deq.begin();

        EXPECT_EQ(*it++, 1);
        EXPECT_EQ(*++it, 3);
        EXPECT_EQ(*it--, 3);
        EXPECT_EQ(*--it, 1);
    }

    TEST_F(operator_tests, arithmetic) {
        static_assert([] {
            int_deque deq = across_blocks();
            mutable_iterator it = deq.begin();
            it += 2;
            const bool moved = *it == 3 && *(it - 1) == 2;
            it -= 2;
            return moved && *(1 + it) == 2 && *(it + 2) == 3 &&
                   deq.end() - it == 3;
        }());

        SUCCEED();
    }

    TEST_F(operator_tests, ordering) {
        int_deque deq = across_blocks();

        EXPECT_LT(deq.begin(), deq.end());
        EXPECT_EQ(deq.begin() + 3, deq.end());
        EXPECT_EQ(deq.begin() <=> deq.begin(), std::strong_ordering::equal);
    }
} // namespace containers::detail::deque::iterator_testing
