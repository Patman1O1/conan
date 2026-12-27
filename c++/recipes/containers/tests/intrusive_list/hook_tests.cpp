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
#include "containers/intrusive_list.hpp"
#include "containers/intrusive_list_hook.hpp"

namespace containers::intrusive_list_hook_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_list;
    using containers::intrusive_list_hook;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public intrusive_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            constexpr explicit item(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct item&,
                const struct item&
            ) noexcept = default;
        };

        // ── `struct incomparable` Definition ────────────────────────────────
        struct incomparable : public intrusive_list_hook<> {};

        // ── `struct first_tag` Definition ───────────────────────────────────
        struct first_tag {};

        // ── `struct second_tag` Definition ──────────────────────────────────
        struct second_tag {};

        // ── `struct two_hooks` Definition ───────────────────────────────────
        // Defaults its comparisons although it has two hooks.
        struct two_hooks : public intrusive_list_hook<struct first_tag>,
                           public intrusive_list_hook<struct second_tag> {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const struct two_hooks&,
                const struct two_hooks&
            ) noexcept -> bool = default;
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_unlinked) {
        static_assert(!intrusive_list_hook<>().is_linked());
        static_assert(
            std::is_nothrow_default_constructible_v<intrusive_list_hook<>>
        );
        static_assert(sizeof(intrusive_list_hook<>) == 2 * sizeof(void*));

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_and_move__give_unlinked_hooks) {
        item original(1);
        intrusive_list<item> items;
        items.push_back(original);

        const item copied(original);
        const item moved(std::move(original));

        EXPECT_FALSE(copied.is_linked());
        EXPECT_FALSE(moved.is_linked());
        EXPECT_EQ(moved.value, 1);
        EXPECT_TRUE(original.is_linked());
        EXPECT_EQ(&items.front(), &original);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, assignment__keeps_links) {
        item linked(1);
        item other(2);
        intrusive_list<item> items;
        items.push_back(linked);

        linked = other;
        EXPECT_TRUE(linked.is_linked());
        EXPECT_FALSE(other.is_linked());
        EXPECT_EQ(items.front().value, 2);

        linked.value = 3;
        other = std::move(linked);
        EXPECT_TRUE(linked.is_linked());
        EXPECT_FALSE(other.is_linked());
        EXPECT_EQ(other.value, 3);
        EXPECT_EQ(items.size(), 1U);
    }

    TEST_F(operator_tests, comparisons__let_elements_default_theirs) {
        static_assert(intrusive_list_hook<>() == intrusive_list_hook<>());
        static_assert(item(1) == item(1));
        static_assert(item(1) != item(2));
        static_assert(item(1) < item(2));
        static_assert(std::three_way_comparable<item, std::strong_ordering>);
        static_assert(two_hooks() == two_hooks());

        // Being linked makes no difference
        item linked(1);
        intrusive_list<item> items;
        items.push_back(linked);
        EXPECT_EQ(linked, item(1));
    }

    TEST_F(operator_tests, comparisons__are_not_inherited) {
        static_assert(!std::equality_comparable<incomparable>);
        static_assert(!std::totally_ordered<incomparable>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_linked__follows_membership) {
        item first(1);
        item second(2);
        {
            intrusive_list<item> items;
            items.push_back(first);
            items.push_back(second);
            EXPECT_TRUE(first.is_linked());
            EXPECT_TRUE(second.is_linked());

            items.pop_back();
            EXPECT_TRUE(first.is_linked());
            EXPECT_FALSE(second.is_linked());
        }
        EXPECT_FALSE(first.is_linked());
    }

    TEST_F(method_tests, is_linked__is_separate_for_each_tag) {
        two_hooks both;
        intrusive_list<two_hooks, first_tag> firsts;
        firsts.push_back(both);

        EXPECT_TRUE(both.intrusive_list_hook<first_tag>::is_linked());
        EXPECT_FALSE(both.intrusive_list_hook<second_tag>::is_linked());
    }
} // namespace containers::intrusive_list_hook_testing
