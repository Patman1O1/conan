// ISO C Includes

// ISO C++ Includes
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/circular_inplace_vector/storage.hpp"

namespace containers::detail::circular_inplace_vector::storage_testing {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class layout_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, zero_capacity_is_empty_and_trivial) {
        static_assert(std::is_empty_v<storage<int, 0>>);
        static_assert(
            std::is_trivially_default_constructible_v<storage<int, 0>>
        );

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, starts_empty) {
        const storage<int, 3> ring;

        EXPECT_EQ(ring.size(), 0);
        EXPECT_EQ(ring.start(), 0);
    }

    TEST_F(method_tests, positions_count_from_start) {
        storage<int, 3> ring;
        ring.advance(2);

        ring.construct(0, 10);
        ring.construct(1, 11);
        ring.set_size(2);

        EXPECT_EQ(ring.size(), 2);
        EXPECT_EQ(ring.at(0), 10);
        EXPECT_EQ(std::as_const(ring).at(1), 11);
        EXPECT_EQ(&ring.at(0), &ring.buffer()[2].value);
        EXPECT_EQ(&ring.at(1), &ring.buffer()[0].value);
    }

    TEST_F(method_tests, advance_wraps) {
        storage<int, 3> ring;

        ring.advance(2);
        ring.advance(2);
        EXPECT_EQ(ring.start(), 1);

        ring.advance(3);
        EXPECT_EQ(ring.start(), 1);
    }

    TEST_F(method_tests, zero_capacity_stays_empty) {
        storage<int, 0> ring;

        ring.set_size(0);
        ring.advance(0);

        EXPECT_EQ(ring.size(), 0);
        EXPECT_EQ(ring.buffer(), nullptr);
    }
} // namespace containers::detail::circular_inplace_vector::storage_testing
