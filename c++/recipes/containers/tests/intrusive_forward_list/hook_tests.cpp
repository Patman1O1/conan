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
#include "containers/intrusive_forward_list.hpp"
#include "containers/intrusive_forward_list_hook.hpp"

namespace containers::intrusive_forward_list_hook_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_forward_list;

    using containers::intrusive_forward_list_hook;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class layout_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Tags ────────────────────────────────────────────────────────────
        // Never defined, as a tag may be incomplete.
        struct other_tag;

        // ── `struct plain` Definition ───────────────────────────────────────
        // Has no comparisons.
        struct plain : public intrusive_forward_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;
        };

        // ── `struct compared` Definition ────────────────────────────────────
        // Defaults its comparisons, with two hooks.
        struct compared :
            public intrusive_forward_list_hook<>,
            public intrusive_forward_list_hook<other_tag> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr compared(
                const int value
            ) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const struct compared&,
                const struct compared&
            ) noexcept -> bool = default;

            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct compared&,
                const struct compared&
            ) noexcept -> std::strong_ordering = default;
        };

        // ── `struct has_next` Definition ────────────────────────────────────
        struct has_next {
            // ── Fields ──────────────────────────────────────────────────────
            int next = 5;
        };

        // ── `struct mixed` Definition ───────────────────────────────────────
        // Gets a member named `next` from another base.
        struct mixed :
            public intrusive_forward_list_hook<>,
            public has_next {};
    } // namespace

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, is_one_pointer) {
        static_assert(sizeof(intrusive_forward_list_hook<>) == sizeof(void*));

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_unlinked) {
        const intrusive_forward_list_hook<> hook;

        EXPECT_FALSE(hook.is_linked());
        static_assert(
            std::is_nothrow_default_constructible_v<
                intrusive_forward_list_hook<>
            >
        );
    }

    TEST_F(constructor_tests, copy_constructor__is_unlinked) {
        struct plain src;
        src.value = 3;
        intrusive_forward_list<plain> list;
        list.push_front(src);

        const struct plain dst = src;

        EXPECT_EQ(dst.value, 3);
        EXPECT_FALSE(dst.is_linked());
        EXPECT_TRUE(src.is_linked());
    }

    TEST_F(constructor_tests, move_constructor__leaves_source_linked) {
        struct plain src;
        intrusive_forward_list<plain> list;
        list.push_front(src);

        const struct plain dst = std::move(src);

        EXPECT_FALSE(dst.is_linked());
        EXPECT_TRUE(src.is_linked());
        EXPECT_EQ(&list.front(), &src);
        static_assert(std::is_nothrow_move_constructible_v<plain>);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(
            std::is_trivially_destructible_v<intrusive_forward_list_hook<>>
        );

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, assignment__changes_no_links) {
        struct plain linked;
        struct plain unlinked;
        linked.value = 1;
        unlinked.value = 2;
        intrusive_forward_list<plain> list;
        list.push_front(linked);

        linked = unlinked;
        EXPECT_TRUE(linked.is_linked());
        EXPECT_EQ(linked.value, 2);

        linked.value = 7;
        unlinked = std::move(linked);
        EXPECT_FALSE(unlinked.is_linked());
        EXPECT_TRUE(linked.is_linked());
        EXPECT_EQ(unlinked.value, 7);
    }

    TEST_F(operator_tests, comparison__can_be_defaulted) {
        struct compared one(1);
        const struct compared also_one(1);
        const struct compared two(2);
        intrusive_forward_list<compared> list;
        list.push_front(one);

        // Being linked is not part of the value.
        EXPECT_TRUE(one == also_one);
        EXPECT_FALSE(one == two);
        EXPECT_TRUE(one < two);
    }

    TEST_F(operator_tests, comparison__is_not_inherited) {
        static_assert(std::equality_comparable<intrusive_forward_list_hook<>>);
        static_assert(!std::equality_comparable<plain>);
        static_assert(!std::three_way_comparable<plain>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_linked__last_and_only_element) {
        struct plain first;
        struct plain last;
        intrusive_forward_list<plain> list;

        list.push_front(last);
        EXPECT_TRUE(last.is_linked());

        list.push_front(first);
        EXPECT_TRUE(first.is_linked());
        EXPECT_TRUE(last.is_linked());

        list.pop_front();
        EXPECT_FALSE(first.is_linked());
        EXPECT_TRUE(last.is_linked());
    }

    TEST_F(method_tests, is_linked__is_separate_for_each_tag) {
        struct compared value(1);
        intrusive_forward_list<compared, other_tag> list;
        list.push_front(value);

        EXPECT_FALSE(value.intrusive_forward_list_hook<>::is_linked());
        EXPECT_TRUE(
            value.intrusive_forward_list_hook<other_tag>::is_linked()
        );
    }

    TEST_F(method_tests, names_do_not_clash) {
        const struct mixed value;

        EXPECT_EQ(value.next, 5);
    }
} // namespace containers::intrusive_forward_list_hook_testing
