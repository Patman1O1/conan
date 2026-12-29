// ISO C Includes

// ISO C++ Includes
#include <compare>
#include <concepts>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/intrusive_circular_list.hpp"

namespace containers::detail::intrusive_circular_list::hook_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_circular_list_hook;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class layout_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        // Defaults its comparisons, which also compare the hook.
        struct item : public intrusive_circular_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr item(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct item&,
                const struct item&
            ) noexcept = default;
        };

        // ── `struct incomparable` Definition ────────────────────────────────
        struct incomparable : public intrusive_circular_list_hook<> {};

        // ── `struct other_base` Definition ──────────────────────────────────
        struct other_base {
            // ── Fields ──────────────────────────────────────────────────────
            int prev = 1;

            int next = 2;
        };

        // ── `struct named_like_links` Definition ────────────────────────────
        struct named_like_links
            : public other_base,
              public intrusive_circular_list_hook<> {
            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto sum() const noexcept -> int {
                return prev + next;
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_list = containers::intrusive_circular_list<item>;

        using hook = intrusive_circular_list_hook<>;
    } // namespace

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, is_two_pointers) {
        static_assert(sizeof(hook) == 2 * sizeof(void*));

        SUCCEED();
    }

    TEST_F(layout_tests, names__do_not_clash) {
        EXPECT_EQ(named_like_links{}.sum(), 3);
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, are_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<hook>);
        static_assert(std::is_nothrow_copy_constructible_v<hook>);
        static_assert(std::is_nothrow_move_constructible_v<hook>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_and_move__are_unlinked) {
        struct item original(101);
        item_list list;
        list.push_back(original);

        const struct item copy = original;
        const struct item moved = std::move(original);

        EXPECT_FALSE(copy.is_linked());
        EXPECT_FALSE(moved.is_linked());
        EXPECT_EQ(copy.value, 101);
        EXPECT_EQ(&list.front(), &original);
        EXPECT_TRUE(original.is_linked());
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<hook>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, assignment__keeps_both_where_they_are) {
        struct item linked(1);
        struct item loose(2);
        item_list list;
        list.push_back(linked);

        linked = loose;
        EXPECT_TRUE(linked.is_linked());
        EXPECT_EQ(list.front().value, 2);

        loose = std::move(linked);
        EXPECT_FALSE(loose.is_linked());
        EXPECT_TRUE(linked.is_linked());
        EXPECT_EQ(list.size(), 1U);
    }

    TEST_F(operator_tests, comparisons__ignore_links) {
        struct item linked(1);
        item_list list;
        list.push_back(linked);

        EXPECT_TRUE(linked == item(1));
        EXPECT_FALSE(linked == item(2));
        EXPECT_TRUE(linked < item(2));
        static_assert(
            std::same_as<
                std::compare_three_way_result_t<struct item>,
                std::strong_ordering
            >
        );
    }

    TEST_F(operator_tests, comparisons__are_not_inherited) {
        static_assert(std::three_way_comparable<hook>);
        static_assert(!std::equality_comparable<incomparable>);
        static_assert(!std::three_way_comparable<incomparable>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_linked) {
        struct item element(1);
        EXPECT_FALSE(element.is_linked());

        item_list list;
        list.push_back(element);
        EXPECT_TRUE(element.is_linked());

        list.pop_back();
        EXPECT_FALSE(element.is_linked());
    }
} // namespace containers::detail::intrusive_circular_list::hook_testing
