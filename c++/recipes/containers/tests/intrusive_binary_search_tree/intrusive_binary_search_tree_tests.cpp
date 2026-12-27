// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <deque>
#include <functional>
#include <iterator>
#include <memory>
#include <numeric>
#include <random>
#include <ranges>
#include <set>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/intrusive_binary_search_tree.hpp>

namespace containers::intrusive_binary_search_tree_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_binary_search_tree;
    using containers::intrusive_binary_search_tree_hook;
    using ::testing::ElementsAre;
    using ::testing::IsEmpty;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class disposer_tests : public ::testing::Test {};

        class lookup_tests : public ::testing::Test {};

        class tag_tests : public ::testing::Test {};

        class shape_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        // Can't be copied or moved, so a tree that compiles never does so.
        struct item : public intrusive_binary_search_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            constexpr item(const int value) noexcept : value(value) {}

            item(const struct item&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct item&) -> struct item& = delete;

            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct item&,
                const struct item&
            ) noexcept = default;
        };

        // ── `struct item_less` Definition ───────────────────────────────────
        // Transparent, so items can be looked up by their values.
        struct item_less {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;

            // ── Static Methods ──────────────────────────────────────────────
            [[nodiscard]]
            static constexpr auto key(
                const struct item& from
            ) noexcept -> int { return from.value; }

            [[nodiscard]]
            static constexpr auto key(const int from) noexcept -> int {
                return from;
            }

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto operator()(
                const auto& lhs,
                const auto& rhs
            ) const noexcept -> bool { return key(lhs) < key(rhs); }
        };

        // ── `struct tens` Definition ────────────────────────────────────────
        // Stands for every item with this many tens.
        struct tens {
            // ── Fields ──────────────────────────────────────────────────────
            int value;
        };

        // ── `struct tens_less` Definition ───────────────────────────────────
        // Transparent, and finds many items equivalent to one `tens`.
        struct tens_less {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(
                const struct item& lhs,
                const struct item& rhs
            ) const -> bool { return lhs.value < rhs.value; }

            [[nodiscard]]
            auto operator()(
                const struct item& lhs,
                const struct tens& rhs
            ) const -> bool { return lhs.value / 10 < rhs.value; }

            [[nodiscard]]
            auto operator()(
                const struct tens& lhs,
                const struct item& rhs
            ) const -> bool { return lhs.value < rhs.value / 10; }
        };

        // ── `struct counting_less` Definition ───────────────────────────────
        // Counts comparisons, and throws on the one that takes `countdown` to
        // 0.
        struct counting_less {
            // ── Fields ──────────────────────────────────────────────────────
            int* calls;

            int* countdown = nullptr;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(
                const struct item& lhs,
                const struct item& rhs
            ) const -> bool {
                ++*this->calls;
                if (this->countdown != nullptr && --*this->countdown == 0) {
                    throw std::runtime_error("compare");
                }
                return lhs.value < rhs.value;
            }
        };

        // ── `struct tracked` Definition ─────────────────────────────────────
        // Counts the objects not yet destroyed.
        struct tracked : public intrusive_binary_search_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            static inline int live = 0;

            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit tracked(const int value) noexcept : value(value) {
                ++live;
            }

            tracked(const struct tracked&) = delete;

            // ── Destructor ──────────────────────────────────────────────────
            ~tracked() { --live; }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct tracked&) -> struct tracked& = delete;

            [[nodiscard]]
            friend auto operator<(
                const struct tracked& lhs,
                const struct tracked& rhs
            ) noexcept -> bool { return lhs.value < rhs.value; }
        };

        // ── Tags ────────────────────────────────────────────────────────────
        struct by_id;

        struct by_name;

        // ── `struct person` Definition ──────────────────────────────────────
        // Can be in two trees at once.
        struct person : public intrusive_binary_search_tree_hook<by_id>,
                        public intrusive_binary_search_tree_hook<by_name> {
            // ── Fields ──────────────────────────────────────────────────────
            int id;

            std::string name;

            // ── Constructors ────────────────────────────────────────────────
            person(const int id, const std::string_view name)
                : id(id), name(name) {}
        };

        // ── `struct id_less` Definition ─────────────────────────────────────
        struct id_less {
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(
                const struct person& lhs,
                const struct person& rhs
            ) const -> bool { return lhs.id < rhs.id; }
        };

        // ── `struct name_less` Definition ───────────────────────────────────
        struct name_less {
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(
                const struct person& lhs,
                const struct person& rhs
            ) const -> bool { return lhs.name < rhs.name; }
        };

        // ── `struct folder` Definition ──────────────────────────────────────
        // Has a tree of its own type, so the tree's type must be usable while
        // this one is incomplete.
        struct folder : public intrusive_binary_search_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            intrusive_binary_search_tree<folder> children;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<(
                const struct folder& lhs,
                const struct folder& rhs
            ) noexcept -> bool { return lhs.value < rhs.value; }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_tree = intrusive_binary_search_tree<item>;

        using value_tree = intrusive_binary_search_tree<item, item_less>;

        using descending =
            intrusive_binary_search_tree<item, std::greater<item>>;

        // A deque makes items in place, and never moves them.
        using items = std::deque<item>;

        // ── Functions ───────────────────────────────────────────────────────
        [[nodiscard]]
        auto make_items(const std::vector<int>& values) -> items {
            return items(values.begin(), values.end());
        }

        // The values in a tree, after checking that walking it backward, its
        // size and its elements' hooks all agree.
        template<typename Tree>
        [[nodiscard]]
        auto values_of(const Tree& tree) -> std::vector<int> {
            std::vector<int> forward;
            for (const auto& element : tree) {
                EXPECT_TRUE(element.is_linked());
                EXPECT_EQ(&*Tree::iterator_to(element), &element);
                forward.push_back(element.value);
            }

            std::vector<int> backward;
            for (auto it = tree.rbegin(); it != tree.rend(); ++it) {
                backward.push_back(it->value);
            }
            std::ranges::reverse(backward);

            EXPECT_EQ(forward, backward);
            EXPECT_EQ(forward.size(), tree.size());
            EXPECT_EQ(forward.empty(), tree.empty());
            return forward;
        }

        [[nodiscard]]
        auto shuffled(const int count, const unsigned seed)
            -> std::vector<int> {
            std::vector<int> values(static_cast<std::size_t>(count));
            std::iota(values.begin(), values.end(), 0);
            std::ranges::shuffle(values, std::mt19937(seed));
            return values;
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<item_tree::key_type, item>);
        static_assert(std::is_same_v<item_tree::value_type, item>);
        static_assert(std::is_same_v<item_tree::key_compare, std::less<item>>);
        static_assert(
            std::is_same_v<item_tree::value_compare, std::less<item>>
        );
        static_assert(
            std::is_same_v<
                item_tree::hook_type,
                intrusive_binary_search_tree_hook<>
            >
        );
        static_assert(std::is_same_v<item_tree::reference, item&>);
        static_assert(std::is_same_v<item_tree::const_reference, const item&>);
        static_assert(std::is_same_v<item_tree::pointer, item*>);
        static_assert(std::is_same_v<item_tree::const_pointer, const item*>);
        static_assert(std::is_same_v<item_tree::size_type, std::size_t>);
        static_assert(
            std::is_same_v<item_tree::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, ranges_and_iterators) {
        static_assert(std::ranges::bidirectional_range<item_tree>);
        static_assert(std::ranges::sized_range<item_tree>);
        static_assert(std::ranges::common_range<item_tree>);
        static_assert(
            std::is_same_v<std::ranges::range_reference_t<item_tree>, item&>
        );
        static_assert(
            std::is_same_v<
                std::ranges::range_reference_t<const item_tree>,
                const item&
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, element_may_hold_a_tree_of_itself) {
        struct folder root;
        struct folder child;
        root.children.insert(child);

        EXPECT_EQ(&*root.children.begin(), &child);

        root.children.clear();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const item_tree tree;

        EXPECT_THAT(values_of(tree), IsEmpty());
        EXPECT_EQ(tree.begin(), tree.end());
        static_assert(std::is_nothrow_default_constructible_v<item_tree>);
    }

    TEST_F(constructor_tests, comparator_constructor) {
        int calls = 0;
        items made = make_items({2, 1});
        intrusive_binary_search_tree<item, counting_less> tree{
            counting_less{&calls}
        };
        tree.insert_range(made);

        EXPECT_THAT(values_of(tree), ElementsAre(1, 2));
        EXPECT_GT(calls, 0);
        static_assert(
            !std::is_convertible_v<
                counting_less,
                intrusive_binary_search_tree<item, counting_less>
            >
        );
    }

    TEST_F(constructor_tests, iterator_constructor__links_the_objects) {
        items made = make_items({3, 1, 2, 3});
        const item_tree tree(made.begin(), made.end());

        EXPECT_THAT(values_of(tree), ElementsAre(1, 2, 3));
        EXPECT_EQ(&*tree.begin(), &made[1]);
        EXPECT_TRUE(made[0].is_linked());

        // The second 3 is a duplicate.
        EXPECT_FALSE(made[3].is_linked());
    }

    TEST_F(constructor_tests, from_range_constructor) {
        items made = make_items({3, 1, 2});
        const descending tree(std::from_range, made);

        EXPECT_THAT(values_of(tree), ElementsAre(3, 2, 1));
    }

    TEST_F(constructor_tests, ranges__must_give_lvalues) {
        static_assert(
            std::is_constructible_v<item_tree, std::from_range_t, items&>
        );
        static_assert(
            !std::is_constructible_v<
                item_tree,
                std::from_range_t,
                const items&
            >
        );
        static_assert(
            !std::is_constructible_v<
                item_tree,
                std::from_range_t,
                std::vector<int>&
            >
        );
        static_assert(
            !std::is_constructible_v<
                item_tree,
                items::const_iterator,
                items::const_iterator
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copying_is_deleted) {
        static_assert(!std::is_copy_constructible_v<item_tree>);
        static_assert(!std::is_copy_assignable_v<item_tree>);
        static_assert(std::is_nothrow_move_constructible_v<item_tree>);
        static_assert(std::is_nothrow_move_assignable_v<item_tree>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__keeps_iterators) {
        items made = make_items({2, 1, 3});
        item_tree from(std::from_range, made);
        const auto it = from.begin();

        item_tree to(std::move(from));

        EXPECT_EQ(it, to.begin());
        EXPECT_THAT(values_of(to), ElementsAre(1, 2, 3));
        EXPECT_THAT(values_of(from), IsEmpty());

        // Both trees can still be used.
        struct item more(4);
        from.insert(more);
        EXPECT_THAT(values_of(from), ElementsAre(4));
        to.erase(it);
        EXPECT_THAT(values_of(to), ElementsAre(2, 3));

        const item_tree empty{item_tree()};
        EXPECT_THAT(values_of(empty), IsEmpty());
    }

    TEST_F(constructor_tests, deduction_guides) {
        items made = make_items({2, 1});

        const intrusive_binary_search_tree from_iterators(
            made.begin(),
            made.end()
        );
        static_assert(
            std::is_same_v<decltype(from_iterators), const item_tree>
        );
        EXPECT_THAT(values_of(from_iterators), ElementsAre(1, 2));

        items others = make_items({1, 2});
        const intrusive_binary_search_tree from_range(
            std::from_range,
            others,
            std::greater<item>()
        );
        static_assert(std::is_same_v<decltype(from_range), const descending>);
        EXPECT_THAT(values_of(from_range), ElementsAre(2, 1));
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, unlinks_elements) {
        items made = make_items({2, 1, 3});
        { const item_tree tree(std::from_range, made); }

        for (const struct item& each : made) {
            EXPECT_FALSE(each.is_linked());
        }

        // So they can go in another tree.
        const item_tree again(std::from_range, made);
        EXPECT_THAT(values_of(again), ElementsAre(1, 2, 3));
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment) {
        items first = make_items({2, 1, 3});
        items second = make_items({5, 4});
        item_tree from(std::from_range, first);
        item_tree to(std::from_range, second);
        const auto it = from.begin();

        to = std::move(from);

        EXPECT_EQ(it, to.begin());
        EXPECT_THAT(values_of(to), ElementsAre(1, 2, 3));
        EXPECT_THAT(values_of(from), IsEmpty());
        EXPECT_FALSE(second[0].is_linked());
        EXPECT_FALSE(second[1].is_linked());

        item_tree& self = to;
        to = std::move(self);
        EXPECT_THAT(values_of(to), ElementsAre(1, 2, 3));

        to = item_tree();
        EXPECT_THAT(values_of(to), IsEmpty());
    }

    TEST_F(operator_tests, equality__ignores_shape) {
        items first = make_items({1, 2, 3});
        items second = make_items({3, 2, 1});
        items third = make_items({1, 2, 4});

        const item_tree tree(std::from_range, first);

        EXPECT_EQ(tree, item_tree(std::from_range, second));
        EXPECT_NE(tree, item_tree(std::from_range, third));
        EXPECT_NE(tree, item_tree());
    }

    TEST_F(operator_tests, three_way__is_lexicographical) {
        items first = make_items({1, 2, 3});
        items second = make_items({1, 3});
        const item_tree lhs(std::from_range, first);
        const item_tree rhs(std::from_range, second);

        EXPECT_LT(lhs, rhs);
        EXPECT_LT(item_tree(), lhs);
        EXPECT_EQ(lhs <=> lhs, std::strong_ordering::equal);

        // `tracked` has only `<`.
        const intrusive_binary_search_tree<tracked> less_only;
        EXPECT_EQ(less_only <=> less_only, std::weak_ordering::equivalent);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, observers) {
        items made = make_items({1, 2});
        const descending tree(std::from_range, made);

        EXPECT_TRUE(tree.key_comp()(made[1], made[0]));
        EXPECT_TRUE(tree.value_comp()(made[1], made[0]));
        EXPECT_GT(tree.max_size(), 0u);
        EXPECT_EQ(tree.cbegin(), tree.begin());
        EXPECT_EQ(tree.cend(), tree.end());
        EXPECT_EQ(tree.crbegin(), tree.rbegin());
        EXPECT_EQ(tree.crend(), tree.rend());
    }

    TEST_F(method_tests, insert__reports_whether_inserted) {
        struct item first(1);
        struct item duplicate(1);
        item_tree tree;

        const auto [position, inserted] = tree.insert(first);
        EXPECT_TRUE(inserted);
        EXPECT_EQ(&*position, &first);

        const auto [existing, again] = tree.insert(duplicate);
        EXPECT_FALSE(again);
        EXPECT_EQ(&*existing, &first);
        EXPECT_FALSE(duplicate.is_linked());

        // An element that is already here counts as its own duplicate.
        EXPECT_FALSE(tree.insert(first).second);
        EXPECT_EQ(tree.insert(tree.end(), first), tree.begin());
        EXPECT_THAT(values_of(tree), ElementsAre(1));
    }

    TEST_F(method_tests, insert__takes_only_mutable_lvalues) {
        static_assert(requires(item_tree& tree, item& value) {
            tree.insert(value);
        });
        static_assert(![]<typename Tree>(Tree*) {
            return requires(Tree& tree, item&& value) {
                tree.insert(std::move(value));
            };
        }(static_cast<item_tree*>(nullptr)));
        static_assert(![]<typename Tree>(Tree*) {
            return requires(Tree& tree, const item& value) {
                tree.insert(value);
            };
        }(static_cast<item_tree*>(nullptr)));

        SUCCEED();
    }

    TEST_F(method_tests, insert__hint_never_changes_result) {
        for (int value = 0; value <= 6; ++value) {
            for (std::ptrdiff_t at = 0; at <= 3; ++at) {
                items made = make_items({3, 1, 5});
                struct item added(value);
                item_tree tree(std::from_range, made);
                std::set<int> expected{1, 3, 5};

                const auto it = tree.insert(
                    std::next(tree.cbegin(), at),
                    added
                );
                expected.insert(value);

                EXPECT_EQ(it->value, value);
                EXPECT_EQ(
                    values_of(tree),
                    std::vector<int>(expected.begin(), expected.end())
                );
            }
        }
    }

    TEST_F(method_tests, insert__good_hint_is_fast) {
        int calls = 0;
        std::vector<int> values(1'000);
        std::iota(values.begin(), values.end(), 0);
        items made = make_items(values);

        // Without the hints, this would take half a million comparisons.
        intrusive_binary_search_tree<item, counting_less> tree{
            counting_less{&calls}
        };
        for (struct item& each : made) {
            tree.insert(tree.end(), each);
        }

        EXPECT_LE(calls, 1'000);
        EXPECT_EQ(values_of(tree), values);

        tree.clear();
        calls = 0;
        tree.insert_range(made);
        EXPECT_LE(calls, 1'000);
    }

    TEST_F(method_tests, insert__ranges) {
        items first = make_items({3, 1});
        items second = make_items({2, 1});
        item_tree tree;

        tree.insert(first.begin(), first.end());
        tree.insert_range(second | std::views::reverse);

        EXPECT_THAT(values_of(tree), ElementsAre(1, 2, 3));
        EXPECT_TRUE(second[0].is_linked());
        EXPECT_FALSE(second[1].is_linked());
    }

    TEST_F(method_tests, iterator_to) {
        items made = make_items({2, 1, 3});
        item_tree tree(std::from_range, made);
        const struct item& constant = made[2];

        EXPECT_EQ(tree.iterator_to(made[0]), std::next(tree.begin()));
        EXPECT_EQ(item_tree::iterator_to(constant), std::prev(tree.cend()));
        static_assert(
            std::is_same_v<
                decltype(item_tree::iterator_to(constant)),
                item_tree::const_iterator
            >
        );

        EXPECT_EQ(tree.erase(tree.iterator_to(made[0]))->value, 3);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 3));
    }

    TEST_F(method_tests, erase__every_position) {
        // Together these cover every place a hook can be unlinked from.
        for (unsigned seed = 0; seed < 50; ++seed) {
            for (int value = 0; value < 8; ++value) {
                items made = make_items(shuffled(8, seed));
                item_tree tree(std::from_range, made);
                std::vector<int> expected(8);
                std::iota(expected.begin(), expected.end(), 0);

                const auto it = tree.erase(std::next(tree.begin(), value));
                expected.erase(expected.begin() + value);

                EXPECT_EQ(it, std::next(tree.begin(), value));
                EXPECT_EQ(values_of(tree), expected);
                EXPECT_EQ(
                    std::ranges::count_if(made, &item::is_linked),
                    7
                );
            }
        }
    }

    TEST_F(method_tests, erase__keeps_other_iterators) {
        items made = make_items(shuffled(100, 3));
        item_tree tree(std::from_range, made);
        std::vector<item_tree::iterator> positions;
        for (auto it = tree.begin(); it != tree.end(); ++it) {
            positions.push_back(it);
        }

        for (std::size_t i = 0; i < positions.size(); i += 2) {
            tree.erase(positions[i]);
        }

        auto it = tree.begin();
        for (std::size_t i = 1; i < positions.size(); i += 2, ++it) {
            EXPECT_EQ(positions[i], it);
            EXPECT_EQ(positions[i]->value, static_cast<int>(i));
        }
        EXPECT_EQ(it, tree.end());
    }

    TEST_F(method_tests, erase__range_and_key) {
        items made = make_items({4, 2, 6, 1, 3, 5, 7});
        item_tree tree(std::from_range, made);

        const auto it = tree.erase(
            std::next(tree.begin()),
            std::next(tree.cbegin(), 3)
        );
        EXPECT_EQ(it->value, 4);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 4, 5, 6, 7));

        EXPECT_EQ(tree.erase(item(5)), 1u);
        EXPECT_EQ(tree.erase(item(5)), 0u);
        EXPECT_FALSE(made[5].is_linked());

        // The key can be the element itself.
        EXPECT_EQ(tree.erase(made[0]), 1u);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 6, 7));

        EXPECT_EQ(tree.erase(tree.end(), tree.end()), tree.end());
        EXPECT_EQ(tree.erase(tree.begin(), tree.end()), tree.end());
        EXPECT_THAT(values_of(tree), IsEmpty());
    }

    TEST_F(method_tests, clear) {
        items made = make_items({2, 1, 3});
        item_tree tree(std::from_range, made);

        tree.clear();
        EXPECT_THAT(values_of(tree), IsEmpty());
        EXPECT_TRUE(std::ranges::none_of(made, &item::is_linked));

        tree.clear();
        tree.insert_range(made);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 2, 3));
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        items first = make_items({2, 1, 3});
        items second = make_items({4});
        item_tree lhs(std::from_range, first);
        item_tree rhs(std::from_range, second);
        item_tree empty;
        const auto it = lhs.begin();

        lhs.swap(rhs);
        EXPECT_EQ(it, rhs.begin());
        EXPECT_THAT(values_of(lhs), ElementsAre(4));
        EXPECT_THAT(values_of(rhs), ElementsAre(1, 2, 3));

        swap(rhs, empty);
        EXPECT_THAT(values_of(rhs), IsEmpty());
        EXPECT_THAT(values_of(empty), ElementsAre(1, 2, 3));

        empty.swap(empty);
        EXPECT_THAT(values_of(empty), ElementsAre(1, 2, 3));
    }

    TEST_F(method_tests, merge) {
        items first = make_items({1, 3, 5});
        items second = make_items({4, 3, 2, 1});
        item_tree tree(std::from_range, first);
        descending source(std::from_range, second);
        const auto it = descending::iterator_to(second[0]);

        tree.merge(source);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 2, 3, 4, 5));
        EXPECT_THAT(values_of(source), ElementsAre(3, 1));

        // The iterator went along with its element.
        EXPECT_EQ(it, tree.iterator_to(second[0]));

        tree.merge(tree);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 2, 3, 4, 5));

        item_tree target;
        target.merge(std::move(source));
        EXPECT_THAT(values_of(target), ElementsAre(1, 3));
        EXPECT_THAT(values_of(source), IsEmpty());
    }

    TEST_F(method_tests, random_operations__match_set) {
        items made = make_items(shuffled(64, 5));
        item_tree tree;
        std::set<int> expected;
        std::mt19937 random(7);

        for (int step = 0; step < 5'000; ++step) {
            struct item& each = made[random() % made.size()];
            if (each.is_linked()) {
                tree.erase(tree.iterator_to(each));
                expected.erase(each.value);
            } else {
                tree.insert(each);
                expected.insert(each.value);
            }

            ASSERT_EQ(
                values_of(tree),
                std::vector<int>(expected.begin(), expected.end())
            );
        }
    }

    // ── Disposer Tests ──────────────────────────────────────────────────────
    TEST_F(disposer_tests, erase_and_dispose__frees_elements) {
        using tree_type = intrusive_binary_search_tree<tracked>;
        using deleter = std::default_delete<tracked>;

        tree_type tree;
        for (const int value : {4, 2, 6, 1, 3, 5, 7}) {
            tree.insert(*new tracked(value));
        }
        EXPECT_EQ(tracked::live, 7);

        EXPECT_EQ(tree.erase_and_dispose(tree.begin(), deleter())->value, 2);
        EXPECT_EQ(tree.erase_and_dispose(tree.cbegin(), deleter())->value, 3);
        EXPECT_EQ(tracked::live, 5);

        // The key can be the element that is freed.
        EXPECT_EQ(tree.erase_and_dispose(*tree.begin(), deleter()), 1u);
        EXPECT_EQ(tree.erase_and_dispose(tracked(3), deleter()), 0u);
        EXPECT_THAT(values_of(tree), ElementsAre(4, 5, 6, 7));

        const auto it = tree.erase_and_dispose(
            tree.begin(),
            std::next(tree.begin(), 2),
            deleter()
        );
        EXPECT_EQ(it->value, 6);
        EXPECT_EQ(tracked::live, 2);

        tree.clear_and_dispose(deleter());
        EXPECT_THAT(values_of(tree), IsEmpty());
        EXPECT_EQ(tracked::live, 0);
    }

    TEST_F(disposer_tests, disposer__gets_unlinked_elements_in_order) {
        items made = make_items({4, 2, 6, 1, 3, 5, 7});
        item_tree tree(std::from_range, made);
        std::vector<int> disposed;

        tree.clear_and_dispose([&](struct item* const each) {
            EXPECT_FALSE(each->is_linked());
            disposed.push_back(each->value);
        });

        EXPECT_THAT(disposed, ElementsAre(1, 2, 3, 4, 5, 6, 7));
    }

    TEST_F(disposer_tests, disposer__may_move_elements_to_another_tree) {
        items made = make_items({2, 1, 3});
        item_tree from(std::from_range, made);
        descending to;

        from.clear_and_dispose([&](struct item* const each) {
            to.insert(*each);
        });

        EXPECT_THAT(values_of(from), IsEmpty());
        EXPECT_THAT(values_of(to), ElementsAre(3, 2, 1));
    }

    TEST_F(disposer_tests, disposer__keeps_its_state) {
        items made = make_items({2, 1, 3});
        item_tree tree(std::from_range, made);
        std::vector<int> counts;

        // One disposer sees every element, though it is passed by value.
        tree.clear_and_dispose([&, count = 0](struct item*) mutable {
            counts.push_back(++count);
        });

        EXPECT_THAT(counts, ElementsAre(1, 2, 3));
    }

    // ── Lookup Tests ────────────────────────────────────────────────────────
    TEST_F(lookup_tests, matches_set) {
        std::vector<int> values;
        for (const int value : shuffled(50, 2)) {
            values.push_back(value * 2);
        }
        items made = make_items(values);
        item_tree tree(std::from_range, made);
        const item_tree& constant = tree;
        const std::set<int> expected(values.begin(), values.end());

        const auto matches = [&](const auto it, const auto at) -> bool {
            return at == expected.end()
                ? it == tree.cend()
                : it != tree.cend() && it->value == *at;
        };
        for (int value = -1; value <= 100; ++value) {
            const struct item key(value);

            EXPECT_TRUE(matches(tree.find(key), expected.find(value)));
            EXPECT_TRUE(matches(constant.find(key), expected.find(value)));
            EXPECT_EQ(tree.count(key), expected.count(value));
            EXPECT_EQ(tree.contains(key), expected.contains(value));
            EXPECT_TRUE(
                matches(tree.lower_bound(key), expected.lower_bound(value))
            );
            EXPECT_TRUE(
                matches(constant.lower_bound(key), expected.lower_bound(value))
            );
            EXPECT_TRUE(
                matches(tree.upper_bound(key), expected.upper_bound(value))
            );
            EXPECT_TRUE(
                matches(constant.upper_bound(key), expected.upper_bound(value))
            );
            EXPECT_EQ(
                tree.equal_range(key),
                std::pair(tree.lower_bound(key), tree.upper_bound(key))
            );
            EXPECT_EQ(
                constant.equal_range(key),
                std::pair(constant.lower_bound(key), constant.upper_bound(key))
            );
        }
    }

    TEST_F(lookup_tests, empty_tree) {
        const item_tree tree;

        EXPECT_EQ(tree.find(item(1)), tree.end());
        EXPECT_EQ(tree.lower_bound(item(1)), tree.end());
        EXPECT_EQ(tree.upper_bound(item(1)), tree.end());
        EXPECT_FALSE(tree.contains(item(1)));
    }

    TEST_F(lookup_tests, constness__follows_the_tree) {
        using iterator = item_tree::iterator;
        using const_iterator = item_tree::const_iterator;

        item_tree tree;
        const item_tree& constant = tree;
        const struct item key(1);

        static_assert(std::is_same_v<decltype(tree.find(key)), iterator>);
        static_assert(
            std::is_same_v<decltype(constant.find(key)), const_iterator>
        );
        static_assert(
            std::is_same_v<decltype(tree.lower_bound(key)), iterator>
        );
        static_assert(
            std::is_same_v<decltype(constant.upper_bound(key)), const_iterator>
        );

        SUCCEED();
    }

    TEST_F(lookup_tests, transparent__takes_other_types) {
        items made = make_items({2, 1, 3});
        value_tree tree(std::from_range, made);
        const value_tree& constant = tree;

        EXPECT_EQ(&*tree.find(2), &made[0]);
        EXPECT_EQ(&*constant.find(2), &made[0]);
        EXPECT_EQ(tree.find(4), tree.end());
        EXPECT_EQ(tree.count(3), 1u);
        EXPECT_TRUE(tree.contains(1));
        EXPECT_EQ(&*tree.lower_bound(2), &made[0]);
        EXPECT_EQ(&*constant.upper_bound(2), &made[2]);
        EXPECT_EQ(&*tree.equal_range(2).second, &made[2]);
        EXPECT_EQ(tree.erase(2), 1u);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 3));
    }

    TEST_F(lookup_tests, transparent__many_equivalent) {
        items made = make_items({21, 5, 13, 11, 34, 19, 27});
        intrusive_binary_search_tree<item, tens_less> tree(
            std::from_range,
            made
        );

        EXPECT_EQ(tree.count(tens(1)), 3u);
        EXPECT_EQ(tree.lower_bound(tens(1))->value, 11);
        EXPECT_EQ(tree.upper_bound(tens(1))->value, 21);
        EXPECT_EQ(tree.erase(tens(1)), 3u);
        EXPECT_THAT(values_of(tree), ElementsAre(5, 21, 27, 34));

        std::vector<int> disposed;
        const auto dispose = [&](struct item* const each) {
            disposed.push_back(each->value);
        };
        EXPECT_EQ(tree.erase_and_dispose(tens(2), dispose), 2u);
        EXPECT_THAT(disposed, ElementsAre(21, 27));
    }

    TEST_F(lookup_tests, transparent__iterators_stay_iterators) {
        items made = make_items({1, 2, 3, 4});
        value_tree tree(std::from_range, made);
        const auto dispose = [](struct item*) {};

        auto position = tree.begin();
        static_assert(
            std::is_same_v<
                decltype(tree.erase(position)),
                value_tree::iterator
            >
        );
        position = tree.erase(position);
        EXPECT_EQ(position->value, 2);
        position = tree.erase_and_dispose(position, dispose);
        EXPECT_EQ(position->value, 3);
        position = tree.erase_and_dispose(tree.cbegin(), dispose);
        EXPECT_EQ(position->value, 4);
    }

    // ── Tag Tests ───────────────────────────────────────────────────────────
    TEST_F(tag_tests, object_in_two_trees) {
        std::deque<person> people;
        people.emplace_back(1, "Cy");
        people.emplace_back(2, "Al");
        people.emplace_back(3, "Bo");

        intrusive_binary_search_tree<person, id_less, by_id> ids(
            std::from_range,
            people
        );
        intrusive_binary_search_tree<person, name_less, by_name> names(
            std::from_range,
            people
        );
        const auto id_view = ids | std::views::transform(&person::id);
        const auto name_view = names | std::views::transform(&person::name);

        EXPECT_THAT(
            std::vector<int>(id_view.begin(), id_view.end()),
            ElementsAre(1, 2, 3)
        );
        EXPECT_THAT(
            std::vector<std::string>(name_view.begin(), name_view.end()),
            ElementsAre("Al", "Bo", "Cy")
        );

        // Leaving one tree doesn't affect the other.
        struct person& al = people[1];
        ids.erase(ids.iterator_to(al));
        EXPECT_FALSE(
            al.intrusive_binary_search_tree_hook<by_id>::is_linked()
        );
        EXPECT_TRUE(
            al.intrusive_binary_search_tree_hook<by_name>::is_linked()
        );
        EXPECT_EQ(ids.size(), 2u);
        EXPECT_EQ(&*names.begin(), &al);
    }

    // ── Shape Tests ─────────────────────────────────────────────────────────
    TEST_F(shape_tests, tall_tree__never_recurses) {
        constexpr int count = 200'000;
        std::vector<int> values(count);
        std::iota(values.begin(), values.end(), 0);
        items made = make_items(values);

        // Each element is under the one before it.
        item_tree tree(std::from_range, made);
        EXPECT_TRUE(std::ranges::is_sorted(tree));
        tree.clear();
        EXPECT_TRUE(std::ranges::none_of(made, &item::is_linked));

        // The same, but leaning the other way.
        for (struct item& each : made | std::views::reverse) {
            tree.insert(tree.begin(), each);
        }
        EXPECT_EQ(tree.size(), static_cast<std::size_t>(count));
        EXPECT_TRUE(std::ranges::is_sorted(tree));
    }

    TEST_F(shape_tests, random_tree__is_short) {
        int calls = 0;
        items made = make_items(shuffled(10'000, 4));
        intrusive_binary_search_tree<item, counting_less> tree{
            counting_less{&calls}
        };
        for (struct item& each : made) {
            tree.insert(each);
        }

        calls = 0;
        for (const struct item& each : made) {
            EXPECT_TRUE(tree.contains(each));
        }

        // A balanced tree would take about 14 each.
        EXPECT_LT(calls / 10'000, 40);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, comparator__leaves_tree_unchanged) {
        int calls = 0;
        int countdown = 0;
        items made = make_items({4, 2, 6});
        struct item added(3);
        intrusive_binary_search_tree<item, counting_less> tree{
            counting_less{&calls, &countdown}
        };
        tree.insert_range(made);

        const auto expect_unchanged = [&](const auto& operation) {
            countdown = 2;
            EXPECT_THROW(operation(), std::runtime_error);
            countdown = 0;
            EXPECT_THAT(values_of(tree), ElementsAre(2, 4, 6));
            EXPECT_FALSE(added.is_linked());
        };
        expect_unchanged([&] { tree.insert(added); });
        expect_unchanged([&] { tree.insert(tree.begin(), added); });
        expect_unchanged([&] { tree.erase(made[1]); });
        expect_unchanged([&] {
            tree.erase_and_dispose(made[1], [](struct item*) {});
        });
    }

    TEST_F(exception_tests, range_constructor__unlinks_elements) {
        int calls = 0;
        int countdown = 4;
        items made = make_items({4, 2, 6, 3, 5});

        EXPECT_THROW(
            (intrusive_binary_search_tree<item, counting_less>(
                std::from_range,
                made,
                counting_less{&calls, &countdown}
            )),
            std::runtime_error
        );
        EXPECT_TRUE(std::ranges::none_of(made, &item::is_linked));
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, works_at_compile_time) {
        constexpr auto check = [] -> bool {
            std::array<item, 5> made{4, 2, 5, 1, 3};
            value_tree tree(std::from_range, made);
            if (!std::ranges::is_sorted(tree) || tree.size() != 5) {
                return false;
            }

            tree.erase(tree.find(2));
            tree.erase(tree.iterator_to(made[0]));
            if (made[0].is_linked() || tree.contains(4)) {
                return false;
            }

            value_tree moved(std::move(tree));
            tree.insert(made[0]);
            swap(tree, moved);
            tree.merge(moved);
            if (!moved.empty() || tree.size() != 4) {
                return false;
            }

            int sum = 0;
            tree.clear_and_dispose([&](struct item* const each) {
                sum += each->value;
            });
            return sum == 13 && tree.empty();
        };
        static_assert(check());

        EXPECT_TRUE(check());
    }

    TEST_F(constexpr_tests, frees_elements_at_compile_time) {
        constexpr auto check = [] -> bool {
            value_tree tree;
            for (const int value : {2, 1, 3}) {
                tree.insert(*new item(value));
            }

            const std::default_delete<item> dispose;
            tree.erase_and_dispose(tree.begin(), dispose);

            // An element reached through an iterator can be freed too.
            struct item* const first = &*tree.begin();
            tree.erase(tree.begin());
            delete first;

            tree.clear_and_dispose(dispose);
            return tree.empty();
        };
        static_assert(check());

        EXPECT_TRUE(check());
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_if__unlinks_matching) {
        items made = make_items({4, 2, 6, 1, 3, 5, 7});
        item_tree tree(std::from_range, made);

        const auto count = erase_if(tree, [](const struct item& each) {
            return each.value % 2 == 0;
        });

        EXPECT_EQ(count, 3u);
        EXPECT_THAT(values_of(tree), ElementsAre(1, 3, 5, 7));
        EXPECT_FALSE(made[0].is_linked());
    }
} // namespace containers::intrusive_binary_search_tree_testing
