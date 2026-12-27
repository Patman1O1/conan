// ISO C++ Includes
#include <compare>
#include <concepts>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/intrusive_avl_tree.hpp>

namespace containers::intrusive_avl_tree_hook_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_avl_tree;
    using containers::intrusive_avl_tree_hook;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public intrusive_avl_tree_hook<> {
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

        // ── `struct two_hooks` Definition ───────────────────────────────────
        struct two_hooks :
            public intrusive_avl_tree_hook<struct first_tag>,
            public intrusive_avl_tree_hook<struct second_tag> {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct two_hooks&,
                const struct two_hooks&
            ) noexcept = default;
        };

        // ── `struct incomparable` Definition ────────────────────────────────
        struct incomparable : public intrusive_avl_tree_hook<> {};

        // ── `struct box` Definition ─────────────────────────────────────────
        // Its members have the names that links might have.
        struct box {
            // ── Fields ──────────────────────────────────────────────────────
            int height = 1;

            int left = 2;

            int right = 3;

            int parent = 4;
        };

        // ── `struct boxed` Definition ───────────────────────────────────────
        struct boxed : public box, public intrusive_avl_tree_hook<> {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_unlinked) {
        constexpr intrusive_avl_tree_hook<> hook;

        static_assert(!hook.is_linked());
        static_assert(
            std::is_nothrow_default_constructible_v<intrusive_avl_tree_hook<>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_and_move__are_unlinked) {
        struct item original(1);
        intrusive_avl_tree<struct item> tree;
        tree.insert(original);

        const struct item copy(original);
        const struct item moved(std::move(original));

        EXPECT_EQ(copy.value, 1);
        EXPECT_FALSE(copy.is_linked());
        EXPECT_EQ(moved.value, 1);
        EXPECT_FALSE(moved.is_linked());

        // The original stays in its tree.
        EXPECT_TRUE(original.is_linked());
        EXPECT_EQ(&*tree.begin(), &original);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, assignment__keeps_links) {
        struct item linked(1);
        struct item unlinked(1);
        intrusive_avl_tree<struct item> tree;
        tree.insert(linked);

        unlinked = linked;
        EXPECT_FALSE(unlinked.is_linked());

        linked = unlinked;
        linked = std::move(unlinked);
        EXPECT_TRUE(linked.is_linked());
        EXPECT_EQ(&*tree.begin(), &linked);
        EXPECT_EQ(std::next(tree.begin()), tree.end());
    }

    TEST_F(operator_tests, comparison__ignores_links) {
        struct item linked(1);
        intrusive_avl_tree<struct item> tree;
        tree.insert(linked);

        EXPECT_EQ(linked, item(1));
        EXPECT_LT(linked, item(2));
        EXPECT_EQ(two_hooks(), two_hooks());
        static_assert(
            std::is_same_v<
                std::compare_three_way_result_t<struct item>,
                std::strong_ordering
            >
        );
    }

    TEST_F(operator_tests, comparison__needs_own_operators) {
        // Otherwise all objects of such a class would seem equal.
        static_assert(!std::equality_comparable<struct incomparable>);
        static_assert(!std::totally_ordered<struct incomparable>);
        static_assert(std::equality_comparable<intrusive_avl_tree_hook<>>);

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_linked__follows_tree) {
        struct item only(1);
        {
            intrusive_avl_tree<struct item> tree;
            EXPECT_FALSE(only.is_linked());

            // A lone element has no other element to link to.
            tree.insert(only);
            EXPECT_TRUE(only.is_linked());

            tree.erase(tree.begin());
            EXPECT_FALSE(only.is_linked());

            tree.insert(only);
            tree.clear();
            EXPECT_FALSE(only.is_linked());

            tree.insert(only);
        }
        EXPECT_FALSE(only.is_linked());
    }

    TEST_F(method_tests, is_linked__per_tag) {
        struct two_hooks both;
        intrusive_avl_tree<
            struct two_hooks,
            std::less<struct two_hooks>,
            struct second_tag
        > tree;
        tree.insert(both);

        EXPECT_FALSE(
            both.intrusive_avl_tree_hook<struct first_tag>::is_linked()
        );
        EXPECT_TRUE(
            both.intrusive_avl_tree_hook<struct second_tag>::is_linked()
        );
    }

    TEST_F(method_tests, members__keep_their_names) {
        const struct boxed object;

        EXPECT_EQ(object.height, 1);
        EXPECT_EQ(object.left, 2);
        EXPECT_EQ(object.right, 3);
        EXPECT_EQ(object.parent, 4);
    }
} // namespace containers::intrusive_avl_tree_hook_testing
