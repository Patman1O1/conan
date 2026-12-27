// ISO C++ Includes
#include <compare>
#include <concepts>
#include <type_traits>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/intrusive_binary_search_tree.hpp>

namespace containers::intrusive_binary_search_tree_hook_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_binary_search_tree;
    using containers::intrusive_binary_search_tree_hook;

    namespace {
        // ── `struct item` Definition ────────────────────────────────────────
        struct item : public intrusive_binary_search_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit item(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            // Only possible because hooks can be compared.
            [[nodiscard]]
            friend auto operator<=>(
                const struct item&,
                const struct item&
            ) noexcept = default;
        };

        // ── `struct incomparable` Definition ────────────────────────────────
        struct incomparable : public intrusive_binary_search_tree_hook<> {};

        // ── `struct named_like_links` Definition ────────────────────────────
        // Has another base with names that a tree's links would also use.
        struct named_like_links {
            // ── Fields ──────────────────────────────────────────────────────
            int parent = 1;

            int left = 2;

            int right = 3;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto next() const noexcept -> int { return 4; }
        };

        // ── `struct widget` Definition ──────────────────────────────────────
        struct widget : public named_like_links,
                        public intrusive_binary_search_tree_hook<> {};

        // ── Type Aliases ────────────────────────────────────────────────────
        using hook = intrusive_binary_search_tree_hook<>;

        using item_tree = intrusive_binary_search_tree<item>;

        // ── Test Fixtures ───────────────────────────────────────────────────
        class constructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};
    } // namespace

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_unlinked) {
        constexpr hook unlinked;

        static_assert(!unlinked.is_linked());
        static_assert(std::is_nothrow_default_constructible_v<hook>);
        static_assert(sizeof(hook) == 3 * sizeof(void*));

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_and_move__are_unlinked) {
        struct item original(1);
        item_tree tree;
        tree.insert(original);

        const struct item copy = original;
        const struct item moved = std::move(original);

        EXPECT_EQ(copy.value, 1);
        EXPECT_FALSE(copy.is_linked());
        EXPECT_FALSE(moved.is_linked());
        EXPECT_TRUE(original.is_linked());
        EXPECT_EQ(&*tree.begin(), &original);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, assignment__leaves_links) {
        struct item first(1);
        struct item second(2);
        struct item outside(1);
        item_tree tree;
        tree.insert(first);
        tree.insert(second);

        // `first` stays in the tree, and `outside` stays out of it.
        first = outside;
        EXPECT_TRUE(first.is_linked());
        outside = second;
        EXPECT_FALSE(outside.is_linked());
        first = std::move(outside);
        EXPECT_TRUE(first.is_linked());

        EXPECT_EQ(&*tree.begin(), &first);
        EXPECT_EQ(&*std::next(tree.begin()), &second);
    }

    TEST_F(operator_tests, comparison__ignores_links) {
        struct item linked(1);
        const struct item unlinked(1);
        item_tree tree;
        tree.insert(linked);

        EXPECT_EQ(linked, unlinked);
        EXPECT_EQ(linked <=> unlinked, std::strong_ordering::equal);
        EXPECT_LT(linked, item(2));
    }

    TEST_F(operator_tests, comparison__is_not_given_to_elements) {
        static_assert(std::three_way_comparable<hook>);
        static_assert(!std::equality_comparable<incomparable>);
        static_assert(!std::three_way_comparable<incomparable>);
        static_assert(
            !std::is_invocable_v<
                std::less<>,
                const incomparable&,
                const incomparable&
            >
        );

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, is_linked) {
        struct item only(1);
        {
            item_tree tree;
            EXPECT_FALSE(only.is_linked());

            tree.insert(only);
            EXPECT_TRUE(only.is_linked());

            tree.erase(tree.begin());
            EXPECT_FALSE(only.is_linked());

            tree.insert(only);
        }
        EXPECT_FALSE(only.is_linked());
    }

    TEST_F(method_tests, names__do_not_clash) {
        const struct widget made;

        EXPECT_EQ(made.parent, 1);
        EXPECT_EQ(made.left, 2);
        EXPECT_EQ(made.right, 3);
        EXPECT_EQ(made.next(), 4);
        EXPECT_FALSE(made.is_linked());
    }
} // namespace containers::intrusive_binary_search_tree_hook_testing
