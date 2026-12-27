// ISO C Includes

// ISO C++ Includes

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/detail/intrusive_circular_list/hook.hpp"
#include "containers/detail/intrusive_circular_list/hook_traits.hpp"

namespace containers::detail::intrusive_circular_list::hook_traits_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_circular_list_hook;

    using intrusive_circular_list::hook_traits;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class static_method_tests : public ::testing::Test {};

        // ── Tags ────────────────────────────────────────────────────────────
        struct first_tag;

        struct second_tag;

        // ── `struct item` Definition ────────────────────────────────────────
        struct item
            : public intrusive_circular_list_hook<first_tag>,
              public intrusive_circular_list_hook<second_tag> {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            // ── Operators ───────────────────────────────────────────────────
            // Taking the address of an element must not call this.
            auto operator&() const -> const struct item* = delete;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using first_traits = hook_traits<item, first_tag>;

        using second_traits = hook_traits<item, second_tag>;
    } // namespace

    // ── Static Method Tests ─────────────────────────────────────────────────
    TEST_F(static_method_tests, round_trip) {
        struct item element;
        element.value = 101;

        EXPECT_EQ(
            first_traits::to_value(first_traits::to_node(element)).value,
            101
        );
        EXPECT_EQ(
            second_traits::to_value(second_traits::to_node(element)).value,
            101
        );
    }

    TEST_F(static_method_tests, tags__have_their_own_nodes) {
        struct item element;

        EXPECT_NE(
            first_traits::to_node(element),
            second_traits::to_node(element)
        );
    }

    TEST_F(static_method_tests, round_trip__is_constexpr) {
        static_assert([] {
            struct item element;
            element.value = 7;
            return second_traits::to_value(
                second_traits::to_node(element)
            ).value == 7;
        }());

        SUCCEED();
    }
} // namespace containers::detail::intrusive_circular_list::hook_traits_testing
