// ISO C Includes

// ISO C++ Includes
#include <compare>
#include <limits>
#include <string>
#include <type_traits>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include "collections/detail/btree/synth_three_way_fn.hpp"

namespace collections::detail::btree::synth_three_way_fn_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using collections::detail::btree::synth_three_way_fn;
    using collections::detail::btree::synth_three_way_result;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        // ── Constants ───────────────────────────────────────────────────────
        constexpr synth_three_way_fn synth_three_way;

        // ── `struct less_only` Definition ───────────────────────────────────
        // Has `<` but not `<=>`, so it is ordered with `<`.
        struct less_only {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<(
                const struct less_only& lhs,
                const struct less_only& rhs
            ) noexcept -> bool {
                return lhs.value < rhs.value;
            }
        };

        // ── `struct three_way_only` Definition ──────────────────────────────
        // Has `<=>`, which also gives it `<` and `==`.
        struct three_way_only {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct three_way_only&,
                const struct three_way_only&
            ) noexcept = default;
        };

        // ── `struct reversed_less` Definition ───────────────────────────────
        // Has `<=>`, and a `<` that orders the other way, so the result shows
        // which of the two was used.
        struct reversed_less {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct reversed_less&,
                const struct reversed_less&
            ) noexcept = default;

            [[nodiscard]]
            friend constexpr auto operator<(
                const struct reversed_less& lhs,
                const struct reversed_less& rhs
            ) noexcept -> bool {
                return lhs.value > rhs.value;
            }
        };

        // ── `struct unordered` Definition ───────────────────────────────────
        // Has neither `<` nor `<=>`.
        struct unordered {
            // ── Fields ──────────────────────────────────────────────────────
            int value;
        };
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, synth_three_way_result__strong_ordering) {
        static_assert(
            std::is_same_v<synth_three_way_result<int>, std::strong_ordering>
        );
        static_assert(
            std::is_same_v<
                synth_three_way_result<struct three_way_only>,
                std::strong_ordering
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, synth_three_way_result__partial_ordering) {
        static_assert(
            std::is_same_v<
                synth_three_way_result<double>,
                std::partial_ordering
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, synth_three_way_result__weak_ordering) {
        static_assert(
            std::is_same_v<
                synth_three_way_result<struct less_only>,
                std::weak_ordering
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_trivial) {
        static_assert(
            std::is_trivially_default_constructible_v<
                struct synth_three_way_fn
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_default_constructible_v<struct synth_three_way_fn>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_trivial) {
        static_assert(
            std::is_trivially_copy_constructible_v<struct synth_three_way_fn>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_trivial) {
        static_assert(
            std::is_trivially_move_constructible_v<struct synth_three_way_fn>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, is_empty) {
        static_assert(std::is_empty_v<struct synth_three_way_fn>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(
            std::is_trivially_destructible_v<struct synth_three_way_fn>
        );

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, function_call__is_invocable) {
        static_assert(
            std::is_invocable_v<const struct synth_three_way_fn&, int, int>
        );
        static_assert(
            std::is_invocable_v<
                const struct synth_three_way_fn&,
                struct less_only,
                struct less_only
            >
        );

        SUCCEED();
    }

    TEST_F(operator_tests, function_call__is_not_invocable_without_less) {
        static_assert(
            !std::is_invocable_v<
                const struct synth_three_way_fn&,
                struct unordered,
                struct unordered
            >
        );

        SUCCEED();
    }

    TEST_F(operator_tests, function_call__three_way_comparable) {
        static_assert(synth_three_way(1, 2) == std::strong_ordering::less);
        static_assert(synth_three_way(2, 2) == std::strong_ordering::equal);
        static_assert(synth_three_way(3, 2) == std::strong_ordering::greater);

        SUCCEED();
    }

    TEST_F(operator_tests, function_call__three_way_comparable_class) {
        constexpr struct three_way_only one{1};
        constexpr struct three_way_only two{2};

        static_assert(synth_three_way(one, two) < 0);
        static_assert(synth_three_way(one, one) == 0);
        static_assert(synth_three_way(two, one) > 0);

        SUCCEED();
    }

    TEST_F(operator_tests, function_call__less_than_comparable) {
        constexpr struct less_only one{1};
        constexpr struct less_only two{2};

        static_assert(
            synth_three_way(one, two) == std::weak_ordering::less
        );
        static_assert(
            synth_three_way(one, one) == std::weak_ordering::equivalent
        );
        static_assert(
            synth_three_way(two, one) == std::weak_ordering::greater
        );

        SUCCEED();
    }

    TEST_F(operator_tests, function_call__prefers_three_way) {
        constexpr struct reversed_less one{1};
        constexpr struct reversed_less two{2};

        static_assert(two < one);
        static_assert(synth_three_way(one, two) < 0);
        static_assert(synth_three_way(two, one) > 0);

        SUCCEED();
    }

    TEST_F(operator_tests, function_call__mixed_types) {
        static_assert(synth_three_way(1, 2L) < 0);
        static_assert(synth_three_way(2L, 1) > 0);

        const std::string text = "b";

        EXPECT_TRUE(synth_three_way(text, "c") < 0);
        EXPECT_TRUE(synth_three_way("c", text) > 0);
        EXPECT_TRUE(synth_three_way(text, "b") == 0);
    }

    TEST_F(operator_tests, function_call__unordered) {
        constexpr double nan = std::numeric_limits<double>::quiet_NaN();

        EXPECT_EQ(synth_three_way(nan, 1.0), std::partial_ordering::unordered);
        EXPECT_EQ(synth_three_way(1.0, nan), std::partial_ordering::unordered);
    }
} // namespace collections::detail::btree::synth_three_way_fn_testing
