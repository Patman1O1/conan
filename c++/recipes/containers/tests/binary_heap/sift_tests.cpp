// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <deque>
#include <functional>
#include <memory>
#include <numeric>
#include <random>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/binary_heap/sift.hpp"

namespace containers::detail::binary_heap::sift_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using binary_heap::heapify;
    using binary_heap::sift_down;
    using binary_heap::sift_up;
    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class sift_up_tests : public ::testing::Test {};

        class sift_down_tests : public ::testing::Test {};

        class heapify_tests : public ::testing::Test {};

        // ── `struct counted_less` Definition ────────────────────────────────
        // Counts its calls. It can't be copied, so it must be passed by
        // reference.
        struct counted_less {
            // ── Fields ──────────────────────────────────────────────────────
            int calls = 0;

            // ── Constructors ────────────────────────────────────────────────
            counted_less() = default;

            counted_less(const struct counted_less&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct counted_less&
            ) -> struct counted_less& = delete;

            [[nodiscard]]
            auto operator()(const int lhs, const int rhs) -> bool {
                ++this->calls;
                return lhs < rhs;
            }
        };
    } // namespace

    // ── Sift Up Tests ───────────────────────────────────────────────────────
    TEST_F(sift_up_tests, greatest__goes_to_top) {
        std::vector<int> values{9, 5, 8, 1, 0};
        std::less<int> comp;

        sift_up(values.begin(), 0, 4, 10, comp);

        EXPECT_THAT(values, ElementsAre(10, 9, 8, 1, 5));
    }

    TEST_F(sift_up_tests, equivalent__stays_below) {
        std::vector<int> values{9, 5, 8, 0};
        struct counted_less comp;

        sift_up(values.begin(), 0, 3, 5, comp);

        EXPECT_THAT(values, ElementsAre(9, 5, 8, 5));
        EXPECT_EQ(comp.calls, 1);
    }

    TEST_F(sift_up_tests, stops_at_top) {
        std::vector<int> values{1, 5, 8, 0};
        std::less<int> comp;

        sift_up(values.begin(), 1, 3, 10, comp);

        EXPECT_THAT(values, ElementsAre(1, 10, 8, 5));
    }

    // ── Sift Down Tests ─────────────────────────────────────────────────────
    TEST_F(sift_down_tests, one_element) {
        std::vector<int> values{0};
        struct counted_less comp;

        sift_down(values.begin(), 1, 0, 7, comp);

        EXPECT_THAT(values, ElementsAre(7));
        EXPECT_EQ(comp.calls, 0);
    }

    TEST_F(sift_down_tests, last_element_without_sibling) {
        std::vector<int> values{0, 5};
        std::less<int> comp;

        sift_down(values.begin(), 2, 0, 3, comp);
        EXPECT_THAT(values, ElementsAre(5, 3));

        sift_down(values.begin(), 2, 0, 7, comp);
        EXPECT_THAT(values, ElementsAre(7, 3));
    }

    TEST_F(sift_down_tests, follows_greater_child) {
        std::vector<int> values{0, 7, 9, 1, 2, 8, 3};
        std::less<int> comp;

        sift_down(values.begin(), 7, 0, 4, comp);

        EXPECT_THAT(values, ElementsAre(9, 7, 8, 1, 2, 4, 3));
    }

    // ── Heapify Tests ───────────────────────────────────────────────────────
    TEST_F(heapify_tests, every_order_of_few_elements) {
        for (int n = 0; n <= 7; ++n) {
            std::vector<int> order(static_cast<std::size_t>(n));
            std::iota(order.begin(), order.end(), 0);
            do {
                std::vector<int> values = order;
                std::less<int> comp;

                heapify(values.begin(), n, comp);

                ASSERT_TRUE(std::ranges::is_heap(values));
                ASSERT_TRUE(std::ranges::is_permutation(values, order));
            } while (std::ranges::next_permutation(order).found);
        }
    }

    TEST_F(heapify_tests, linear_comparisons) {
        std::mt19937 random(1);
        for (const int n : {10, 100, 1000, 10000}) {
            std::vector<int> values(static_cast<std::size_t>(n));
            std::iota(values.begin(), values.end(), 0);
            std::ranges::shuffle(values, random);
            struct counted_less comp;

            heapify(values.begin(), n, comp);

            EXPECT_TRUE(std::ranges::is_heap(values));
            // The most that `std::make_heap` may use.
            EXPECT_LE(comp.calls, 3 * n);
        }
    }

    TEST_F(heapify_tests, move_only_elements) {
        std::vector<std::unique_ptr<int>> values;
        for (int i = 0; i < 20; ++i) {
            values.push_back(std::make_unique<int>(i));
        }
        const auto less = [](const auto& lhs, const auto& rhs) {
            return *lhs < *rhs;
        };

        heapify(values.begin(), 20, less);

        EXPECT_TRUE(std::ranges::is_heap(values, less));
    }

    TEST_F(heapify_tests, iterators_that_are_not_contiguous) {
        std::deque<int> values{3, 1, 4, 1, 5, 9, 2, 6};
        std::greater<int> comp;

        heapify(values.begin(), 8, comp);

        EXPECT_TRUE(std::ranges::is_heap(values, comp));
    }
} // namespace containers::detail::binary_heap::sift_testing
