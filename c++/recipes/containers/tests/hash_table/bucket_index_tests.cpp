// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <limits>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/hash_table/bucket_index.hpp"

namespace containers::detail::hash_table::bucket_index_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using hash_table::bucket_index;
    using hash_table::min_bucket_count;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class function_tests : public ::testing::Test {};
    } // namespace

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, bucket_index__is_in_range) {
        constexpr std::size_t largest =
            std::numeric_limits<std::size_t>::max();

        for (
            std::size_t count = min_bucket_count;
            count <= largest / 4;
            count *= 2
        ) {
            for (std::size_t hash = 0; hash < 100; ++hash) {
                ASSERT_LT(bucket_index(hash, count), count);
                ASSERT_LT(bucket_index(largest - hash, count), count);
            }
        }
    }

    TEST_F(function_tests, bucket_index__spreads_every_bit) {
        // Hashes that differ only in some bits, wherever those bits are, must
        // not share a few buckets.
        constexpr std::size_t count = 1024;
        for (int shift = 0; shift <= 48; ++shift) {
            std::vector<int> sizes(count);
            for (std::size_t i = 0; i < count; ++i) {
                ++sizes.at(bucket_index(i << shift, count));
            }

            EXPECT_LE(std::ranges::max(sizes), 8) << "shift " << shift;
        }
    }
} // namespace containers::detail::hash_table::bucket_index_testing
