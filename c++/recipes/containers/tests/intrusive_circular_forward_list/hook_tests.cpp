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
#include "containers/intrusive_circular_forward_list.hpp"
#include "containers/intrusive_circular_forward_list_hook.hpp"

namespace containers::intrusive_circular_forward_list_hook_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_circular_forward_list;
    using containers::intrusive_circular_forward_list_hook;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Type Aliases ────────────────────────────────────────────────────
        using hook = intrusive_circular_forward_list_hook<>;

        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public hook {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr item(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto operator<=>(
                const struct item&
            ) const noexcept = default;
        };

        // ── `struct incomparable` Definition ────────────────────────────────
        struct incomparable : public hook {};

        // ── `struct link` Definition ────────────────────────────────────────
        // Has members named like those a list's node might have.
        struct link {
            // ── Fields ──────────────────────────────────────────────────────
            struct link* next = nullptr;

            struct link* node_base = nullptr;
        };

        // ── `struct crowded` Definition ─────────────────────────────────────
        struct crowded : public hook, public link {
            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto has_next() const noexcept -> bool { return next != nullptr; }
        };
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_is_unlinked) {
        static_assert(std::is_nothrow_default_constructible_v<hook>);
        const hook unlinked;

        EXPECT_FALSE(unlinked.is_linked());
    }

    TEST_F(constructor_tests, copy_and_move_are_unlinked) {
        struct item original(1);
        intrusive_circular_forward_list<item> list;
        list.push_back(original);

        const struct item copied(original);
        const struct item moved(std::move(original));

        EXPECT_FALSE(copied.is_linked());
        EXPECT_FALSE(moved.is_linked());
        EXPECT_TRUE(original.is_linked());
        EXPECT_EQ(&list.front(), &original);
        EXPECT_EQ(copied.value, 1);
        static_assert(std::is_nothrow_move_constructible_v<hook>);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<hook>);

        SUCCEED();
    }

#ifndef NDEBUG
    TEST_F(destructor_tests, asserts_unlinked) {
        EXPECT_DEATH(
            {
                intrusive_circular_forward_list<item> list;
                struct item destroyed_first(1);
                list.push_back(destroyed_first);
            },
            "is_linked"
        );
    }
#endif // #ifndef NDEBUG

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, assignment_keeps_both_links) {
        struct item linked(1);
        struct item unlinked(2);
        intrusive_circular_forward_list<item> list;
        list.push_back(linked);

        linked = unlinked;

        EXPECT_TRUE(linked.is_linked());
        EXPECT_EQ(list.front().value, 2);

        linked.value = 3;
        unlinked = std::move(linked);

        EXPECT_FALSE(unlinked.is_linked());
        EXPECT_TRUE(linked.is_linked());
        EXPECT_EQ(unlinked.value, 3);
    }

    TEST_F(operator_tests, elements_can_default_comparisons) {
        struct item linked(1);
        const struct item unlinked(1);
        intrusive_circular_forward_list<item> list;
        list.push_back(linked);

        EXPECT_EQ(linked, unlinked);
        EXPECT_LT(linked, item(2));
        static_assert(
            std::same_as<
                std::compare_three_way_result_t<item>,
                std::strong_ordering
            >
        );
    }

    TEST_F(operator_tests, elements_are_not_compared_as_hooks) {
        static_assert(std::equality_comparable<hook>);

        static_assert(std::three_way_comparable<hook>);

        static_assert(!std::equality_comparable<incomparable>);

        static_assert(!std::three_way_comparable<incomparable>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_linked__follows_list) {
        struct item first(1);
        struct item last(2);
        intrusive_circular_forward_list<item> list;

        list.push_back(first);
        list.push_back(last);

        EXPECT_TRUE(first.is_linked());
        EXPECT_TRUE(last.is_linked());

        list.pop_front();

        EXPECT_FALSE(first.is_linked());
        EXPECT_TRUE(last.is_linked());
    }

    TEST_F(method_tests, names_do_not_clash_with_other_bases) {
        struct crowded element;
        element.next = &element;

        EXPECT_TRUE(element.has_next());
        EXPECT_EQ(element.link::node_base, nullptr);
        EXPECT_FALSE(element.is_linked());
    }
} // namespace containers::intrusive_circular_forward_list_hook_testing
