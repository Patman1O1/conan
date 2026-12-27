// ISO C Includes
#include <cstddef>
#include <cstdlib>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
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
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/intrusive_avl_tree.hpp>

namespace containers::intrusive_avl_tree_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_avl_tree;
    using containers::intrusive_avl_tree_hook;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class dispose_tests : public ::testing::Test {};

        class lookup_tests : public ::testing::Test {};

        class tag_tests : public ::testing::Test {};

        class shape_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        // Can't be copied or moved, so no operation may need to.
        struct item : public intrusive_avl_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr item(const int value) noexcept : value(value) {}

            item(const struct item&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct item&) -> struct item& = delete;

            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct item&,
                const struct item&
            ) noexcept = default;
        };

        // ── `struct value_less` Definition ──────────────────────────────────
        // Transparent, so items can be looked up by their values.
        struct value_less {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;

            // ── Static Methods ──────────────────────────────────────────────
            [[nodiscard]]
            static constexpr auto view(const int value) -> int {
                return value;
            }

            [[nodiscard]]
            static constexpr auto view(const struct item& value) -> int {
                return value.value;
            }

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto operator()(
                const auto& lhs,
                const auto& rhs
            ) const -> bool {
                return view(lhs) < view(rhs);
            }
        };

        // ── `struct tens` Definition ────────────────────────────────────────
        // Stands for every value with this many tens.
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
            ) const -> bool {
                return lhs.value < rhs.value;
            }

            [[nodiscard]]
            auto operator()(
                const struct item& lhs,
                const struct tens& rhs
            ) const -> bool {
                return lhs.value / 10 < rhs.value;
            }

            [[nodiscard]]
            auto operator()(
                const struct tens& lhs,
                const struct item& rhs
            ) const -> bool {
                return lhs.value < rhs.value / 10;
            }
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

        // ── `struct employee` Definition ────────────────────────────────────
        // Can be in two trees at once, in a different order in each.
        struct employee :
            public intrusive_avl_tree_hook<struct by_name>,
            public intrusive_avl_tree_hook<struct by_age> {
            // ── Fields ──────────────────────────────────────────────────────
            std::string name;

            int age;

            // ── Constructors ────────────────────────────────────────────────
            employee(std::string name, const int age)
                : name(std::move(name)), age(age) {}
        };

        // ── `struct name_less` Definition ───────────────────────────────────
        struct name_less {
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(
                const struct employee& lhs,
                const struct employee& rhs
            ) const -> bool {
                return lhs.name < rhs.name;
            }
        };

        // ── `struct age_less` Definition ────────────────────────────────────
        struct age_less {
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(
                const struct employee& lhs,
                const struct employee& rhs
            ) const -> bool {
                return lhs.age < rhs.age;
            }
        };

        // ── `struct folder` Definition ──────────────────────────────────────
        // Holds a tree of its own type, which is incomplete at that point.
        struct folder : public intrusive_avl_tree_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int id;

            intrusive_avl_tree<struct folder> children;

            // ── Constructors ────────────────────────────────────────────────
            explicit folder(const int id) : id(id) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<(
                const struct folder& lhs,
                const struct folder& rhs
            ) noexcept -> bool {
                return lhs.id < rhs.id;
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_tree = intrusive_avl_tree<struct item>;

        using value_tree = intrusive_avl_tree<struct item, struct value_less>;

        using descending =
            intrusive_avl_tree<struct item, std::greater<struct item>>;

        using dynamic_order = intrusive_avl_tree<
            struct item,
            std::function<bool(const struct item&, const struct item&)>
        >;

        using counted_tree =
            intrusive_avl_tree<struct item, struct counting_less>;

        using item_ptr = std::unique_ptr<struct item>;

        // ── Functions ───────────────────────────────────────────────────────
        // Items with the numbers from 0 up to `size`, in order.
        [[nodiscard]]
        auto make_items(const int size) -> std::vector<item_ptr> {
            std::vector<item_ptr> items;
            for (int i = 0; i < size; ++i) {
                items.push_back(std::make_unique<struct item>(i));
            }
            return items;
        }

        // The same, in a fixed random order.
        [[nodiscard]]
        auto shuffled_items(const int size) -> std::vector<item_ptr> {
            std::vector<item_ptr> items = make_items(size);
            std::ranges::shuffle(items, std::mt19937(42));
            return items;
        }

        // The items that `items` points to, as lvalues.
        [[nodiscard]]
        auto deref(const std::vector<item_ptr>& items) {
            return items | std::views::transform(
                [](const item_ptr& ptr) -> struct item& { return *ptr; }
            );
        }

        // Checks every link and height under `node`, and returns the height.
        auto expect_balanced(
            detail::intrusive_avl_tree::hook_base* const node
        ) -> int {
            if (node == nullptr) {
                return 0;
            }

            const auto& links = node->links_;
            if (links.has_left()) {
                EXPECT_EQ(links.left->links_.parent, node);
            }
            if (links.has_right()) {
                EXPECT_EQ(links.right->links_.parent, node);
            }

            const int left = expect_balanced(links.left);
            const int right = expect_balanced(links.right);
            EXPECT_LE(std::abs(left - right), 1);
            EXPECT_EQ(links.height, std::max(left, right) + 1);
            return links.height;
        }

        // Expects `tree` to hold `values`, whichever way it is read, and to be
        // balanced.
        template<typename Tree>
        void expect_holds(Tree& tree, const std::vector<int>& values) {
            EXPECT_EQ(tree.size(), values.size());
            EXPECT_EQ(tree.empty(), values.empty());
            EXPECT_TRUE(
                std::ranges::equal(tree, values, {}, &item::value)
            );
            EXPECT_TRUE(
                std::ranges::equal(
                    tree | std::views::reverse,
                    values | std::views::reverse,
                    {},
                    &item::value
                )
            );

            if (!tree.empty()) {
                using access =
                    detail::intrusive_avl_tree::hook_access<struct item, void>;
                auto* root = access::to_node(*tree.begin());
                while (root->links_.parent->links_.has_parent()) {
                    root = root->links_.parent;
                }
                expect_balanced(root);
            }
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<item_tree::key_type, struct item>);
        static_assert(std::is_same_v<item_tree::value_type, struct item>);
        static_assert(
            std::is_same_v<item_tree::key_compare, std::less<struct item>>
        );
        static_assert(
            std::is_same_v<item_tree::value_compare, std::less<struct item>>
        );
        static_assert(std::is_same_v<item_tree::tag_type, void>);
        static_assert(
            std::is_same_v<item_tree::hook_type, intrusive_avl_tree_hook<>>
        );
        static_assert(std::is_same_v<item_tree::reference, struct item&>);
        static_assert(std::is_same_v<item_tree::pointer, struct item*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, ranges_and_ownership) {
        static_assert(std::ranges::bidirectional_range<item_tree>);
        static_assert(std::ranges::common_range<const item_tree>);
        static_assert(std::ranges::sized_range<item_tree>);
        static_assert(!std::is_copy_constructible_v<item_tree>);
        static_assert(!std::is_copy_assignable_v<item_tree>);
        static_assert(std::is_nothrow_move_constructible_v<item_tree>);
        static_assert(std::is_nothrow_move_assignable_v<item_tree>);
        static_assert(std::is_nothrow_swappable_v<item_tree>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, insert__takes_only_mutable_lvalues) {
        static_assert(
            requires(item_tree& tree, struct item& value) {
                tree.insert(value);
            }
        );
        static_assert(!std::invocable<
            decltype([](auto& tree, auto&& value) requires requires {
                tree.insert(std::forward<decltype(value)>(value));
            } {}),
            item_tree&,
            struct item
        >);
        static_assert(!std::invocable<
            decltype([](auto& tree, auto&& value) requires requires {
                tree.insert(std::forward<decltype(value)>(value));
            } {}),
            item_tree&,
            const struct item&
        >);

        // A range of temporaries has nothing to link.
        static_assert(!std::is_constructible_v<
            item_tree,
            std::from_range_t,
            std::vector<int>
        >);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_and_comparator_constructors) {
        item_tree tree;
        expect_holds(tree, {});
        EXPECT_EQ(tree.begin(), tree.end());

        std::array<struct item, 2> items{item(1), item(2)};
        dynamic_order ordered{std::greater<>()};
        ordered.insert_range(items);
        expect_holds(ordered, {2, 1});
    }

    TEST_F(constructor_tests, range_constructors) {
        std::array<struct item, 4> items{item(3), item(1), item(3), item(2)};
        {
            item_tree tree(items.begin(), items.end());

            expect_holds(tree, {1, 2, 3});
            EXPECT_EQ(&*std::prev(tree.end()), &items[0]);
            EXPECT_FALSE(items[2].is_linked());
        }

        descending tree(std::from_range, items);

        expect_holds(tree, {3, 2, 1});
    }

    TEST_F(constructor_tests, deduction_guides) {
        std::array<struct item, 2> items{item(2), item(1)};
        {
            const intrusive_avl_tree tree(items.begin(), items.end());
            static_assert(
                std::is_same_v<decltype(tree), const item_tree>
            );
        }
        {
            const intrusive_avl_tree tree(
                std::from_range,
                items,
                value_less()
            );
            static_assert(
                std::is_same_v<decltype(tree), const value_tree>
            );
        }

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__takes_elements) {
        const auto items = shuffled_items(20);
        item_tree source(std::from_range, deref(items));
        const auto it = source.begin();

        item_tree tree(std::move(source));

        EXPECT_EQ(tree.begin(), it);
        EXPECT_EQ(tree.size(), 20u);
        expect_holds(source, {});

        // Both can still be used.
        struct item extra(-1);
        source.insert(extra);
        expect_holds(source, {-1});

        item_tree empty;
        item_tree from_empty(std::move(empty));
        expect_holds(from_empty, {});
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, unlinks_elements) {
        const auto items = shuffled_items(100);
        {
            const item_tree tree(std::from_range, deref(items));
            EXPECT_TRUE(
                std::ranges::all_of(deref(items), &item::is_linked)
            );
        }
        EXPECT_TRUE(std::ranges::none_of(deref(items), &item::is_linked));
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment__replaces_elements) {
        std::array<struct item, 2> old_items{item(1), item(2)};
        std::array<struct item, 2> new_items{item(4), item(3)};
        dynamic_order tree(std::from_range, old_items, std::less<>());
        dynamic_order source(std::from_range, new_items, std::greater<>());

        tree = std::move(source);

        expect_holds(tree, {4, 3});
        expect_holds(source, {});
        EXPECT_FALSE(old_items[0].is_linked());

        auto& self = tree;
        tree = std::move(self);
        expect_holds(tree, {4, 3});
    }

    TEST_F(operator_tests, comparison__is_by_element) {
        std::array<struct item, 3> up{item(1), item(2), item(3)};
        std::array<struct item, 3> down{item(3), item(2), item(1)};
        item_tree lhs(std::from_range, up);
        const item_tree rhs(std::from_range, down);

        EXPECT_EQ(lhs, rhs);
        EXPECT_TRUE(std::is_eq(lhs <=> rhs));

        lhs.erase(lhs.begin());

        EXPECT_NE(lhs, rhs);
        EXPECT_GT(lhs, rhs);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, observers) {
        const item_tree tree;

        EXPECT_TRUE(tree.key_comp()(item(1), item(2)));
        EXPECT_TRUE(tree.value_comp()(item(1), item(2)));
        EXPECT_GT(tree.max_size(), 1'000'000u);
        EXPECT_EQ(tree.cbegin(), tree.cend());
        EXPECT_EQ(tree.crbegin(), tree.crend());
    }

    TEST_F(method_tests, insert__links_object_itself) {
        struct item first(1);
        struct item second(1);
        item_tree tree;

        const auto [it, inserted] = tree.insert(first);

        EXPECT_TRUE(inserted);
        EXPECT_EQ(&*it, &first);

        // An equivalent element, or the same one, isn't inserted.
        EXPECT_EQ(tree.insert(second), std::pair(it, false));
        EXPECT_EQ(tree.insert(first), std::pair(it, false));
        EXPECT_EQ(tree.insert(tree.begin(), first), it);
        EXPECT_EQ(tree.insert(tree.end(), first), it);
        EXPECT_FALSE(second.is_linked());
        expect_holds(tree, {1});
    }

    TEST_F(method_tests, insert__hint_never_changes_result) {
        for (int value = -1; value <= 9; ++value) {
            for (int hint = 0; hint <= 5; ++hint) {
                std::array<struct item, 5> items{
                    item(4), item(0), item(6), item(2), item(8)
                };
                struct item extra(value);
                item_tree tree(std::from_range, items);
                std::set<int> expected{0, 2, 4, 6, 8};
                expected.insert(value);

                const auto it =
                    tree.insert(std::next(tree.begin(), hint), extra);

                EXPECT_EQ(it->value, value);
                expect_holds(tree, {expected.begin(), expected.end()});
            }
        }
    }

    TEST_F(method_tests, insert__good_hint_is_fast) {
        int calls = 0;
        const auto items = make_items(1000);
        counted_tree tree(counting_less{&calls});

        for (struct item& value : deref(items)) {
            tree.insert(tree.end(), value);
        }

        EXPECT_LE(calls, 1000);

        tree.clear();
        calls = 0;
        tree.insert_range(deref(items));

        EXPECT_LE(calls, 1000);
    }

    TEST_F(method_tests, iterator_to) {
        const auto items = shuffled_items(20);
        item_tree tree(std::from_range, deref(items));
        const item_tree& view = tree;

        for (struct item& value : deref(items)) {
            EXPECT_EQ(tree.iterator_to(value), tree.find(value));
            EXPECT_EQ(
                view.iterator_to(std::as_const(value)),
                view.find(value)
            );
        }
        static_assert(
            std::is_same_v<
                decltype(view.iterator_to(*items.front())),
                item_tree::const_iterator
            >
        );
    }

    TEST_F(method_tests, erase__every_position) {
        // Between them, these erase nodes with every arrangement of children.
        const auto items = shuffled_items(40);
        for (int erased = 0; erased < 40; ++erased) {
            item_tree tree(std::from_range, deref(items));
            std::vector<int> expected(40);
            std::iota(expected.begin(), expected.end(), 0);
            std::erase(expected, erased);

            const auto position = tree.find(item(erased));
            struct item& value = *position;
            const auto it = tree.erase(position);

            EXPECT_EQ(it, tree.upper_bound(value));
            EXPECT_FALSE(value.is_linked());
            expect_holds(tree, expected);

            // It can go straight back in.
            EXPECT_TRUE(tree.insert(value).second);
        }
    }

    TEST_F(method_tests, erase__range_and_key) {
        const auto items = shuffled_items(8);
        item_tree tree(std::from_range, deref(items));

        const auto it = tree.erase(tree.find(item(2)), tree.find(item(5)));

        EXPECT_EQ(it->value, 5);
        expect_holds(tree, {0, 1, 5, 6, 7});
        EXPECT_EQ(tree.erase(item(4)), 0u);
        EXPECT_EQ(tree.erase(item(5)), 1u);

        // The key may be the element itself.
        EXPECT_EQ(tree.erase(*tree.begin()), 1u);
        expect_holds(tree, {1, 6, 7});

        EXPECT_EQ(tree.erase(tree.cbegin())->value, 6);
        EXPECT_EQ(tree.erase(tree.begin(), tree.begin()), tree.begin());
        EXPECT_EQ(tree.erase(tree.begin(), tree.end()), tree.end());
        expect_holds(tree, {});
        EXPECT_TRUE(std::ranges::none_of(deref(items), &item::is_linked));
    }

    TEST_F(method_tests, clear__allows_reinsertion) {
        const auto items = shuffled_items(100);
        item_tree tree(std::from_range, deref(items));

        tree.clear();
        tree.clear();

        expect_holds(tree, {});
        EXPECT_TRUE(std::ranges::none_of(deref(items), &item::is_linked));

        tree.insert_range(deref(items));

        EXPECT_EQ(tree.size(), 100u);
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        std::array<struct item, 2> low{item(1), item(2)};
        std::array<struct item, 3> high{item(3), item(4), item(5)};
        dynamic_order lhs(std::from_range, low, std::less<>());
        dynamic_order rhs(std::from_range, high, std::greater<>());
        const auto it = lhs.begin();

        swap(lhs, rhs);

        EXPECT_EQ(rhs.begin(), it);
        expect_holds(lhs, {5, 4, 3});
        expect_holds(rhs, {1, 2});

        dynamic_order empty;
        empty.swap(rhs);

        expect_holds(rhs, {});
        expect_holds(empty, {1, 2});

        empty.swap(empty);

        expect_holds(empty, {1, 2});
    }

    TEST_F(method_tests, merge__other_comparator) {
        std::array<struct item, 3> items{item(1), item(3), item(5)};
        std::array<struct item, 4> others{item(1), item(2), item(5), item(6)};
        item_tree tree(std::from_range, items);
        descending source(std::from_range, others);
        const auto it = source.begin();

        tree.merge(source);

        expect_holds(tree, {1, 2, 3, 5, 6});
        expect_holds(source, {5, 1});
        EXPECT_EQ(it, std::prev(tree.end()));

        tree.merge(tree);
        tree.merge(std::move(source));

        expect_holds(tree, {1, 2, 3, 5, 6});
    }

    // ── Dispose Tests ───────────────────────────────────────────────────────
    TEST_F(dispose_tests, clear_and_dispose__frees_in_order) {
        std::vector<int> disposed;
        item_tree tree;
        for (item_ptr& ptr : shuffled_items(100)) {
            tree.insert(*ptr.release());
        }

        tree.clear_and_dispose([&](struct item* const value) {
            EXPECT_FALSE(value->is_linked());
            disposed.push_back(value->value);
            delete value;
        });

        EXPECT_EQ(disposed.size(), 100u);
        EXPECT_TRUE(std::ranges::is_sorted(disposed));
        expect_holds(tree, {});
    }

    TEST_F(dispose_tests, erase_and_dispose__frees_each_once) {
        // A leak or a double free here fails under a sanitizer.
        value_tree tree;
        for (item_ptr& ptr : shuffled_items(10)) {
            tree.insert(*ptr.release());
        }
        constexpr std::default_delete<struct item> free;

        EXPECT_EQ(tree.erase_and_dispose(tree.begin(), free)->value, 1);
        EXPECT_EQ(tree.erase_and_dispose(tree.cbegin(), free)->value, 2);
        EXPECT_EQ(
            tree.erase_and_dispose(tree.find(4), tree.find(6), free)->value,
            6
        );
        EXPECT_EQ(tree.erase_and_dispose(7, free), 1u);
        EXPECT_EQ(tree.erase_and_dispose(7, free), 0u);

        // The key may be the element that is freed.
        EXPECT_EQ(tree.erase_and_dispose(*tree.begin(), free), 1u);
        expect_holds(tree, {3, 6, 8, 9});

        EXPECT_EQ(
            tree.erase_and_dispose(tree.begin(), tree.end(), free),
            tree.end()
        );
        expect_holds(tree, {});
    }

    TEST_F(dispose_tests, disposer__is_not_copied) {
        // Each call must reach the one disposer, or its count would be lost.
        std::array<struct item, 3> items{item(1), item(2), item(3)};
        item_tree tree(std::from_range, items);
        int total = 0;

        tree.erase_and_dispose(
            tree.begin(),
            std::prev(tree.end()),
            [&total, count = 0](struct item*) mutable { total = ++count; }
        );

        EXPECT_EQ(total, 2);
    }

    // ── Lookup Tests ────────────────────────────────────────────────────────
    TEST_F(lookup_tests, matches_set) {
        const auto items = shuffled_items(100);
        value_tree tree;
        std::set<int> expected;
        for (struct item& value : deref(items)) {
            if (value.value % 2 == 0) {
                tree.insert(value);
                expected.insert(value.value);
            }
        }
        const value_tree& view = tree;

        const auto offset = [&](const value_tree::const_iterator it) {
            return std::distance(view.begin(), it);
        };
        const auto expected_offset = [&](const auto it) {
            return std::distance(expected.begin(), it);
        };

        // Look up with both kinds of key, in both kinds of tree.
        const auto check = [&](auto& subject, const auto& key, const int i) {
            EXPECT_EQ(offset(subject.find(key)),
                      expected_offset(expected.find(i)));
            EXPECT_EQ(offset(subject.lower_bound(key)),
                      expected_offset(expected.lower_bound(i)));
            EXPECT_EQ(offset(subject.upper_bound(key)),
                      expected_offset(expected.upper_bound(i)));
            EXPECT_EQ(subject.count(key), expected.count(i));
            EXPECT_EQ(subject.contains(key), expected.contains(i));

            const auto [first, last] = subject.equal_range(key);
            EXPECT_EQ(first, subject.lower_bound(key));
            EXPECT_EQ(last, subject.upper_bound(key));
        };
        for (int i = -1; i <= 100; ++i) {
            const struct item key(i);
            check(tree, key, i);
            check(view, key, i);
            check(tree, i, i);
            check(view, i, i);
        }
    }

    TEST_F(lookup_tests, empty_tree) {
        const item_tree tree;

        EXPECT_EQ(tree.find(item(1)), tree.end());
        EXPECT_EQ(tree.lower_bound(item(1)), tree.end());
        EXPECT_EQ(tree.upper_bound(item(1)), tree.end());
        EXPECT_FALSE(tree.contains(item(1)));
        EXPECT_EQ(tree.count(item(1)), 0u);
    }

    TEST_F(lookup_tests, transparent__many_equivalent) {
        const auto items = shuffled_items(50);
        intrusive_avl_tree<struct item, struct tens_less> tree(
            std::from_range,
            deref(items)
        );

        EXPECT_EQ(tree.count(tens{2}), 10u);
        EXPECT_EQ(tree.find(tens{2})->value, 20);
        EXPECT_EQ(tree.upper_bound(tens{2})->value, 30);
        EXPECT_EQ(tree.erase(tens{2}), 10u);
        EXPECT_EQ(tree.erase(tens{9}), 0u);
        EXPECT_EQ(tree.size(), 40u);
        EXPECT_FALSE(tree.contains(tens{2}));

        // An iterator is still taken as one, not as a key.
        tree.erase(tree.begin());
        EXPECT_EQ(tree.begin()->value, 1);
    }

    // ── Tag Tests ───────────────────────────────────────────────────────────
    TEST_F(tag_tests, one_object_in_two_trees) {
        std::array<struct employee, 3> staff{
            employee("Bo", 30), employee("Al", 50), employee("Cy", 40)
        };
        intrusive_avl_tree<struct employee, struct name_less, struct by_name>
            names(std::from_range, staff);
        intrusive_avl_tree<struct employee, struct age_less, struct by_age>
            ages(std::from_range, staff);

        EXPECT_EQ(&*names.begin(), &staff[1]);
        EXPECT_EQ(&*ages.begin(), &staff[0]);

        // Find an object in one tree, and its neighbour in the other.
        const auto it = ages.iterator_to(*names.begin());
        EXPECT_EQ(std::prev(it)->name, "Cy");

        ages.erase(it);

        EXPECT_EQ(ages.size(), 2u);
        EXPECT_EQ(names.size(), 3u);
    }

    TEST_F(tag_tests, tree_inside_its_own_element) {
        struct folder child(1);
        struct folder grandchild(2);
        struct folder root(0);
        root.children.insert(child);
        child.children.insert(grandchild);

        EXPECT_EQ(root.children.begin()->children.begin()->id, 2);

        // Unlink the elements before they are destroyed.
        child.children.clear();
        root.children.clear();
    }

    // ── Shape Tests ─────────────────────────────────────────────────────────
    TEST_F(shape_tests, sorted_insertion__stays_balanced) {
        // These orders make a tree that doesn't rebalance into a chain.
        constexpr int size = 300;
        const auto items = make_items(size);
        const auto expect_order = [&](const auto index) {
            item_tree tree;
            for (int i = 0; i < size; ++i) {
                tree.insert(*items.at(static_cast<std::size_t>(index(i))));

                std::vector<int> expected;
                for (int j = 0; j <= i; ++j) {
                    expected.push_back(index(j));
                }
                std::ranges::sort(expected);
                expect_holds(tree, expected);
            }
        };

        expect_order([](const int i) { return i; });
        expect_order([](const int i) { return size - 1 - i; });
        expect_order([](const int i) {
            return i % 2 == 0 ? i / 2 : size - 1 - i / 2;
        });
    }

    TEST_F(shape_tests, random_operations__match_set) {
        const auto items = make_items(200);
        item_tree tree;
        descending other;
        std::set<int> expected;
        std::set<int> other_expected;
        std::mt19937 random(1);

        for (int step = 0; step < 20'000; ++step) {
            struct item& value = *items.at(random() % items.size());
            const int number = value.value;

            switch (random() % 8) {
            case 0:
            case 1:
            case 2:
                if (!value.is_linked()) {
                    EXPECT_TRUE(tree.insert(value).second);
                    expected.insert(number);
                }
                break;
            case 3:
                if (!value.is_linked()) {
                    EXPECT_TRUE(other.insert(value).second);
                    other_expected.insert(number);
                }
                break;
            case 4:
            case 5:
                EXPECT_EQ(tree.erase(value), expected.erase(number));
                break;
            case 6:
                if (expected.contains(number)) {
                    tree.erase(tree.iterator_to(value));
                    expected.erase(number);
                }
                break;
            case 7:
                if (random() % 20 == 0) {
                    tree.merge(other);
                    expected.merge(other_expected);
                }
                break;
            }

            ASSERT_NO_FATAL_FAILURE(
                expect_holds(tree, {expected.begin(), expected.end()})
            );
            EXPECT_EQ(other.size(), other_expected.size());
        }
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, comparator__leaves_tree_unchanged) {
        const auto items = shuffled_items(20);
        struct item extra(100);
        int calls = 0;
        int countdown = -1;
        counted_tree tree(counting_less{&calls, &countdown});
        tree.insert_range(deref(items));
        std::vector<int> expected(20);
        std::iota(expected.begin(), expected.end(), 0);

        countdown = 3;
        EXPECT_THROW(tree.insert(extra), std::runtime_error);
        countdown = 1;
        EXPECT_THROW(tree.insert(tree.end(), extra), std::runtime_error);
        countdown = 3;
        EXPECT_THROW(tree.erase(*items.front()), std::runtime_error);
        countdown = -1;

        EXPECT_FALSE(extra.is_linked());
        expect_holds(tree, expected);
    }

    TEST_F(exception_tests, constructor__unlinks_elements) {
        const auto items = shuffled_items(20);
        int calls = 0;
        int countdown = 30;

        EXPECT_THROW(
            counted_tree(
                std::from_range,
                deref(items),
                counting_less{&calls, &countdown}
            ),
            std::runtime_error
        );
        EXPECT_TRUE(std::ranges::none_of(deref(items), &item::is_linked));
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, links_at_compile_time) {
        static_assert([] {
            std::array<struct item, 6> items{
                item(5), item(3), item(8), item(4), item(1), item(9)
            };
            value_tree tree(std::from_range, items);
            tree.erase(5);
            tree.erase(tree.iterator_to(items[1]));
            value_tree other = std::move(tree);
            swap(tree, other);
            return tree.size() == 4 &&
                other.empty() &&
                tree.contains(4) &&
                tree.lower_bound(5)->value == 8 &&
                tree.rbegin()->value == 9 &&
                &*tree.begin() == &items[4] &&
                !items[0].is_linked();
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, disposes_at_compile_time) {
        // A constant expression can't leak or read freed memory.
        static_assert([] {
            value_tree tree;
            for (int i = 0; i < 20; ++i) {
                tree.insert(*new struct item(i * 7 % 20));
            }
            const auto free = [](struct item* const value) { delete value; };
            tree.erase_and_dispose(*tree.begin(), free);
            tree.erase_and_dispose(tree.find(5), tree.find(9), free);
            const auto size = tree.size();
            tree.clear_and_dispose(free);
            return size == 15 && tree.empty();
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_if__unlinks_matching) {
        const auto items = shuffled_items(10);
        item_tree tree(std::from_range, deref(items));

        EXPECT_EQ(
            containers::erase_if(
                tree,
                [](const struct item& x) { return x.value % 2 == 0; }
            ),
            5u
        );
        expect_holds(tree, {1, 3, 5, 7, 9});
        EXPECT_EQ(std::ranges::count_if(deref(items), &item::is_linked), 5);
    }
} // namespace containers::intrusive_avl_tree_testing
