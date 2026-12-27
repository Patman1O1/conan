// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <deque>
#include <forward_list>
#include <functional>
#include <iterator>
#include <memory>
#include <random>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/intrusive_circular_forward_list.hpp"

namespace containers::intrusive_circular_forward_list_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_circular_forward_list;
    using containers::intrusive_circular_forward_list_hook;
    using ::testing::ElementsAre;
    using ::testing::ElementsAreArray;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class circular_tests : public ::testing::Test {};

        class splice_tests : public ::testing::Test {};

        class ordering_tests : public ::testing::Test {};

        class dispose_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── Tags ────────────────────────────────────────────────────────────
        struct other_tag;

        // ── `struct item` Definition ────────────────────────────────────────
        // Compared by value only, so that tests can tell equal items apart by
        // their id.
        struct item :
            public intrusive_circular_forward_list_hook<>,
            public intrusive_circular_forward_list_hook<other_tag> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            constexpr item(const int value, const int id = 0) noexcept
                : value(value), id(id) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> bool { return lhs.value == rhs.value; }

            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> std::strong_ordering {
                return lhs.value <=> rhs.value;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto is_linked() const noexcept -> bool {
                using hook = intrusive_circular_forward_list_hook<>;
                return this->hook::is_linked();
            }
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Has a list of its own type, which is incomplete there.
        struct tree : public intrusive_circular_forward_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            intrusive_circular_forward_list<tree> children;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_list = intrusive_circular_forward_list<item>;

        using other_list = intrusive_circular_forward_list<item, other_tag>;

        // ── Functions ───────────────────────────────────────────────────────
        [[nodiscard]]
        auto values_of(const auto& list) -> std::vector<int> {
            std::vector<int> values;
            for (const struct item& element : list) {
                values.push_back(element.value);
            }
            return values;
        }

        [[nodiscard]]
        auto ids_of(const auto& list) -> std::vector<int> {
            std::vector<int> ids;
            for (const struct item& element : list) {
                ids.push_back(element.id);
            }
            return ids;
        }

        // Adding at the end shows whether the last node is right.
        void expect_last_is_right(item_list& list) {
            struct item added(-1);
            const auto length = std::ranges::distance(list);
            list.push_back(added);

            EXPECT_EQ(std::ranges::distance(list), length + 1);
            EXPECT_EQ(&*std::ranges::next(list.begin(), length), &added);

            list.erase_after(std::next(list.before_begin(), length));
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, are_as_expected) {
        static_assert(std::same_as<item_list::value_type, item>);
        static_assert(std::same_as<item_list::reference, item&>);
        static_assert(std::same_as<item_list::const_reference, const item&>);
        static_assert(std::same_as<item_list::pointer, item*>);
        static_assert(std::same_as<item_list::const_pointer, const item*>);
        static_assert(std::same_as<item_list::size_type, std::size_t>);
        static_assert(
            std::same_as<
                other_list::hook_type,
                intrusive_circular_forward_list_hook<other_tag>
            >
        );
        static_assert(std::ranges::forward_range<item_list>);
        static_assert(std::ranges::common_range<const item_list>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_is_empty) {
        static_assert(std::is_nothrow_default_constructible_v<item_list>);
        const item_list list;

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(list.begin(), list.end());
    }

    TEST_F(constructor_tests, iterators_and_range) {
        std::array<item, 3> items{1, 2, 3};

        {
            const item_list list(items.begin(), items.end());

            EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3));
            EXPECT_EQ(&list.front(), &items[0]);
            EXPECT_EQ(&list.back(), &items[2]);
        }

        const item_list list(
            std::from_range,
            items | std::views::reverse
        );

        EXPECT_THAT(values_of(list), ElementsAre(3, 2, 1));
    }

    TEST_F(constructor_tests, needs_existing_elements) {
        // Neither copies nor constant objects can be linked.
        static_assert(
            !std::is_constructible_v<
                item_list,
                std::from_range_t,
                const std::vector<item>&
            >
        );
        static_assert(
            !std::is_constructible_v<
                item_list,
                std::from_range_t,
                std::vector<int>&
            >
        );
        static_assert(
            !std::is_constructible_v<item_list, const item*, const item*>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, reference_wrappers) {
        struct item a(1);
        struct item b(2);
        const std::vector<std::reference_wrapper<item>> items{b, a};

        const intrusive_circular_forward_list list(std::from_range, items);

        static_assert(std::same_as<decltype(list), const item_list>);
        EXPECT_THAT(values_of(list), ElementsAre(2, 1));
    }

    TEST_F(constructor_tests, deduction_guides) {
        std::vector<item> items{1, 2};
        const intrusive_circular_forward_list list(items.begin(), items.end());

        static_assert(std::same_as<decltype(list), const item_list>);
        EXPECT_THAT(values_of(list), ElementsAre(1, 2));
    }

    TEST_F(constructor_tests, is_movable_but_not_copyable) {
        static_assert(!std::is_copy_constructible_v<item_list>);
        static_assert(!std::is_copy_assignable_v<item_list>);
        static_assert(std::is_nothrow_move_constructible_v<item_list>);
        static_assert(std::is_nothrow_move_assignable_v<item_list>);
        static_assert(std::is_nothrow_swappable_v<item_list>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_takes_elements) {
        std::array<item, 2> items{1, 2};
        item_list source(std::from_range, items);
        const auto it = source.begin();

        item_list list(std::move(source));

        EXPECT_TRUE(source.empty());
        EXPECT_EQ(list.begin(), it);
        EXPECT_THAT(values_of(list), ElementsAre(1, 2));
        expect_last_is_right(list);
        expect_last_is_right(source);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, unlinks_elements) {
        std::array<item, 2> items{1, 2};

        {
            const item_list list(std::from_range, items);

            EXPECT_TRUE(items[0].is_linked());
        }

        EXPECT_FALSE(items[0].is_linked());
        EXPECT_FALSE(items[1].is_linked());
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment_unlinks_old_elements) {
        std::array<item, 2> old_items{1, 2};
        std::array<item, 2> items{3, 4};
        item_list list(std::from_range, old_items);
        item_list source(std::from_range, items);

        list = std::move(source);

        EXPECT_FALSE(old_items[0].is_linked());
        EXPECT_FALSE(old_items[1].is_linked());
        EXPECT_TRUE(source.empty());
        EXPECT_THAT(values_of(list), ElementsAre(3, 4));

        item_list& self = list;
        list = std::move(self);

        EXPECT_THAT(values_of(list), ElementsAre(3, 4));
    }

    TEST_F(operator_tests, comparisons) {
        std::array<item, 2> items{1, 2};
        std::array<item, 2> same_items{1, 2};
        std::array<item, 1> greater_items{2};
        const item_list list(std::from_range, items);
        const item_list same(std::from_range, same_items);
        const item_list greater(std::from_range, greater_items);

        EXPECT_TRUE(list == same);
        EXPECT_FALSE(list == greater);
        EXPECT_TRUE(list < greater);
        EXPECT_TRUE((list <=> same) == 0);
        EXPECT_TRUE(item_list() < list);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, push_and_pop) {
        struct item a(1);
        struct item b(2);
        struct item c(3);
        item_list list;

        list.push_front(b);
        list.push_front(a);
        list.push_back(c);

        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3));
        EXPECT_EQ(&list.front(), &a);
        EXPECT_EQ(&std::as_const(list).back(), &c);

        list.pop_front();

        EXPECT_FALSE(a.is_linked());

        // An element that was removed can go in again.
        list.push_back(a);

        EXPECT_THAT(values_of(list), ElementsAre(2, 3, 1));

        list.pop_front();
        list.pop_front();
        list.pop_front();

        EXPECT_TRUE(list.empty());
        expect_last_is_right(list);
    }

#ifndef NDEBUG
    TEST_F(method_tests, push__asserts_unlinked) {
        struct item a(1);
        item_list list;
        list.push_back(a);

        EXPECT_DEATH(list.push_back(a), "has_next");
    }
#endif // #ifndef NDEBUG

    TEST_F(method_tests, one_list_per_tag) {
        std::array<item, 3> items{1, 2, 3};
        item_list list(std::from_range, items);
        other_list other(std::from_range, items | std::views::reverse);

        list.pop_front();

        EXPECT_THAT(values_of(list), ElementsAre(2, 3));
        EXPECT_THAT(values_of(other), ElementsAre(3, 2, 1));

        // The elements of one list can be linked into another tag's.
        other.assign_range(list);

        EXPECT_THAT(values_of(other), ElementsAre(2, 3));
    }

    TEST_F(method_tests, iterator_to) {
        std::array<item, 3> items{1, 2, 3};
        item_list list(std::from_range, items);

        const auto it = item_list::iterator_to(items[1]);

        EXPECT_EQ(it, std::next(list.begin()));
        EXPECT_EQ(
            item_list::iterator_to(std::as_const(items[1])),
            std::next(list.cbegin())
        );
        static_assert(
            std::same_as<
                decltype(item_list::iterator_to(std::as_const(items[1]))),
                item_list::const_iterator
            >
        );

        list.erase_after(it);

        EXPECT_THAT(values_of(list), ElementsAre(1, 2));
    }

    TEST_F(method_tests, assign__may_overlap) {
        std::array<item, 4> items{1, 2, 3, 4};
        item_list list(items.begin(), items.begin() + 3);

        list.assign_range(items | std::views::drop(1) | std::views::reverse);

        EXPECT_THAT(values_of(list), ElementsAre(4, 3, 2));
        EXPECT_FALSE(items[0].is_linked());

        list.assign(items.begin(), items.begin() + 1);

        EXPECT_THAT(values_of(list), ElementsAre(1));
        EXPECT_FALSE(items[3].is_linked());
        expect_last_is_right(list);
    }

    TEST_F(method_tests, insert) {
        std::array<item, 7> items{0, 1, 2, 3, 4, 5, 6};
        std::array<item, 2> more{7, 8};
        item_list list;

        auto it = list.insert_after(list.before_begin(), items[2]);

        EXPECT_EQ(&*it, &items[2]);

        it = list.insert_after(it, items.begin() + 3, items.begin() + 5);

        EXPECT_EQ(&*it, &items[4]);
        EXPECT_EQ(list.insert_after(it, items.end(), items.end()), it);

        it = list.insert_range_after(it, items | std::views::drop(6));

        EXPECT_EQ(&*it, &items[6]);

        list.insert_after(item_list::iterator_to(items[4]), items[5]);
        list.prepend_range(items | std::views::take(2));

        EXPECT_THAT(values_of(list), ElementsAre(0, 1, 2, 3, 4, 5, 6));
        expect_last_is_right(list);

        list.append_range(more);

        EXPECT_THAT(values_of(list), ElementsAre(0, 1, 2, 3, 4, 5, 6, 7, 8));
        EXPECT_EQ(&list.back(), &more[1]);
    }

    TEST_F(method_tests, erase_after) {
        std::array<item, 5> items{1, 2, 3, 4, 5};
        item_list list(std::from_range, items);

        EXPECT_EQ(&*list.erase_after(list.begin()), &items[2]);
        EXPECT_FALSE(items[1].is_linked());

        const auto last = item_list::iterator_to(items[4]);

        EXPECT_EQ(list.erase_after(list.begin(), last), last);
        EXPECT_THAT(values_of(list), ElementsAre(1, 5));
        EXPECT_EQ(list.erase_after(list.begin(), last), last);
        EXPECT_EQ(list.erase_after(last, last), last);
        EXPECT_THAT(values_of(list), ElementsAre(1, 5));

        EXPECT_EQ(
            list.erase_after(list.before_begin(), list.end()),
            list.end()
        );
        EXPECT_TRUE(list.empty());
        EXPECT_FALSE(items[0].is_linked());
        expect_last_is_right(list);
    }

    TEST_F(method_tests, clear) {
        std::array<item, 2> items{1, 2};
        item_list list(std::from_range, items);

        list.clear();

        EXPECT_TRUE(list.empty());
        EXPECT_FALSE(items[0].is_linked());
        EXPECT_FALSE(items[1].is_linked());

        list.clear();
        list.append_range(items);

        EXPECT_THAT(values_of(list), ElementsAre(1, 2));
    }

    TEST_F(method_tests, swap) {
        std::array<item, 3> items{1, 2, 3};
        item_list lhs(items.begin(), items.begin() + 2);
        item_list rhs(items.begin() + 2, items.end());
        item_list empty;
        const auto it = lhs.begin();

        lhs.swap(rhs);

        EXPECT_THAT(values_of(lhs), ElementsAre(3));
        EXPECT_THAT(values_of(rhs), ElementsAre(1, 2));
        EXPECT_EQ(rhs.begin(), it);

        lhs.swap(empty);

        EXPECT_TRUE(lhs.empty());
        EXPECT_THAT(values_of(empty), ElementsAre(3));

        lhs.swap(empty);
        lhs.swap(lhs);

        EXPECT_THAT(values_of(lhs), ElementsAre(3));
        expect_last_is_right(lhs);
        expect_last_is_right(rhs);
        expect_last_is_right(empty);
    }

    TEST_F(method_tests, max_size__counts_differences) {
        EXPECT_GT(item_list().max_size(), 0u);
        EXPECT_LE(item_list().max_size(), PTRDIFF_MAX / sizeof(item));
    }

    TEST_F(method_tests, remove) {
        std::array<item, 6> items{1, 2, 1, 1, 3, 1};
        item_list list(std::from_range, items);

        // The argument is itself one of those removed.
        EXPECT_EQ(list.remove(list.front()), 4u);
        EXPECT_THAT(values_of(list), ElementsAre(2, 3));
        EXPECT_FALSE(items[0].is_linked());
        EXPECT_FALSE(items[5].is_linked());
        EXPECT_EQ(list.remove(7), 0u);
        expect_last_is_right(list);

        EXPECT_EQ(
            list.remove_if([](const struct item& x) { return x.value == 2; }),
            1u
        );
        EXPECT_THAT(values_of(list), ElementsAre(3));
    }

    TEST_F(method_tests, unique) {
        std::array<item, 5> items{{
            {1, 0}, {1, 1}, {2, 2}, {1, 3}, {1, 4}
        }};
        item_list list(std::from_range, items);

        EXPECT_EQ(list.unique(), 2u);
        EXPECT_THAT(ids_of(list), ElementsAre(0, 2, 3));
        EXPECT_FALSE(items[4].is_linked());
        expect_last_is_right(list);

        // Compares with the last element kept, in that order.
        EXPECT_EQ(
            list.unique([](const struct item& later, const struct item& kept) {
                return later.id - kept.id == 1;
            }),
            1u
        );
        EXPECT_THAT(ids_of(list), ElementsAre(0, 2));
        EXPECT_EQ(item_list().unique(), 0u);
    }

    TEST_F(method_tests, reverse) {
        std::array<item, 3> items{1, 2, 3};
        item_list list(std::from_range, items);

        list.reverse();

        EXPECT_THAT(values_of(list), ElementsAre(3, 2, 1));
        EXPECT_EQ(&list.back(), &items[0]);
        expect_last_is_right(list);

        item_list empty;
        empty.reverse();

        EXPECT_TRUE(empty.empty());
    }

    // ── Circular Tests ──────────────────────────────────────────────────────
    TEST_F(circular_tests, end__goes_around_to_begin) {
        std::array<item, 2> items{1, 2};
        item_list list(std::from_range, items);

        EXPECT_EQ(std::next(list.end()), list.begin());
        EXPECT_EQ(std::next(list.cend()), list.cbegin());

        const item_list empty;

        EXPECT_EQ(std::next(empty.end()), empty.end());
    }

    TEST_F(circular_tests, rotate__matches_std_rotate) {
        for (std::size_t size = 0; size < 6; ++size) {
            for (std::size_t k = 0; k < 20; ++k) {
                std::deque<item> items;
                std::vector<int> original;
                for (std::size_t i = 0; i < size; ++i) {
                    items.emplace_back(static_cast<int>(i));
                    original.push_back(static_cast<int>(i));
                }
                std::vector<int> expected = original;
                if (size != 0) {
                    std::ranges::rotate(
                        expected,
                        expected.begin() +
                            static_cast<std::ptrdiff_t>(k % size)
                    );
                }
                item_list list(std::from_range, items);

                list.rotate_left(k);

                EXPECT_EQ(values_of(list), expected);
                expect_last_is_right(list);

                list.rotate_right(k);

                EXPECT_EQ(values_of(list), original);
                expect_last_is_right(list);
            }
        }
    }

    // ── Splice Tests ────────────────────────────────────────────────────────
    TEST_F(splice_tests, whole_list) {
        std::array<item, 4> items{1, 2, 3, 4};
        struct item last(5);
        item_list list;
        list.push_back(items[0]);
        list.push_back(items[3]);
        item_list other(items.begin() + 1, items.begin() + 3);

        list.splice_after(list.begin(), other);
        list.splice_after(list.begin(), other);

        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3, 4));
        EXPECT_TRUE(other.empty());

        list.splice_after(
            item_list::iterator_to(list.back()),
            item_list(&last, &last + 1)
        );

        EXPECT_EQ(&list.back(), &last);
        expect_last_is_right(list);
    }

    TEST_F(splice_tests, one_element) {
        std::array<item, 3> items{1, 2, 3};
        item_list list(items.begin(), items.begin() + 1);
        item_list other(items.begin() + 1, items.end());

        list.splice_after(list.begin(), other, other.begin());

        EXPECT_THAT(values_of(list), ElementsAre(1, 3));
        EXPECT_THAT(values_of(other), ElementsAre(2));
        expect_last_is_right(other);

        // Neither of these moves anything.
        list.splice_after(list.begin(), list, list.begin());
        list.splice_after(std::next(list.begin()), list, list.begin());

        EXPECT_THAT(values_of(list), ElementsAre(1, 3));

        list.splice_after(list.before_begin(), list, list.begin());

        EXPECT_THAT(values_of(list), ElementsAre(3, 1));
        expect_last_is_right(list);
    }

    TEST_F(splice_tests, range) {
        std::array<item, 6> items{1, 2, 3, 4, 5, 6};
        item_list list(items.begin(), items.begin() + 2);
        item_list other(items.begin() + 2, items.end());

        list.splice_after(
            list.begin(),
            other,
            other.begin(),
            item_list::iterator_to(items[5])
        );

        EXPECT_THAT(values_of(list), ElementsAre(1, 4, 5, 2));
        EXPECT_THAT(values_of(other), ElementsAre(3, 6));

        // Within one list, and to the end of the range moved.
        const auto last = item_list::iterator_to(items[1]);
        list.splice_after(last, list, list.begin(), last);

        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 4, 5));
        expect_last_is_right(list);
        expect_last_is_right(other);
    }

    // ── Ordering Tests ──────────────────────────────────────────────────────
    TEST_F(ordering_tests, merge__is_stable) {
        std::array<item, 3> items{{{1, 0}, {2, 1}, {4, 2}}};
        std::array<item, 4> others{{{0, 3}, {2, 4}, {4, 5}, {5, 6}}};
        item_list list(std::from_range, items);
        item_list other(std::from_range, others);

        list.merge(other);
        list.merge(list);
        list.merge(item_list());

        EXPECT_THAT(ids_of(list), ElementsAre(3, 0, 1, 4, 2, 5, 6));
        EXPECT_TRUE(other.empty());
        expect_last_is_right(list);
    }

    TEST_F(ordering_tests, sort__matches_stable_sort) {
        std::mt19937 random(42);
        for (int size = 0; size < 70; ++size) {
            std::deque<item> items;
            for (int i = 0; i < size; ++i) {
                items.emplace_back(static_cast<int>(random() % 10), i);
            }
            item_list list(std::from_range, items);
            std::vector<item> expected(items.begin(), items.end());

            std::ranges::stable_sort(expected, {}, &item::value);
            list.sort();

            EXPECT_EQ(ids_of(list), ids_of(expected));
            expect_last_is_right(list);

            std::ranges::stable_sort(expected, std::greater(), &item::id);
            list.sort([](const struct item& lhs, const struct item& rhs) {
                return lhs.id > rhs.id;
            });

            EXPECT_EQ(ids_of(list), ids_of(expected));
        }
    }

    // ── Dispose Tests ───────────────────────────────────────────────────────
    TEST_F(dispose_tests, default_delete_frees_elements) {
        // Leaks and double frees show up under a sanitizer.
        const auto fill = [](item_list& list) {
            for (const int value : {1, 1, 2, 3, 3, 4, 5, 6}) {
                list.push_back(*new item(value));
            }
        };
        const std::default_delete<item> disposer;
        item_list list;
        fill(list);

        list.pop_front_and_dispose(disposer);

        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3, 3, 4, 5, 6));
        EXPECT_EQ(
            list.erase_after_and_dispose(list.begin(), disposer)->value,
            3
        );
        EXPECT_EQ(list.unique_and_dispose(disposer), 1u);
        EXPECT_THAT(values_of(list), ElementsAre(1, 3, 4, 5, 6));

        // The argument is itself disposed of, but must last until the end.
        EXPECT_EQ(list.remove_and_dispose(list.front(), disposer), 1u);
        EXPECT_EQ(
            list.remove_if_and_dispose(
                [](const struct item& x) { return x.value == 4; },
                disposer
            ),
            1u
        );
        EXPECT_THAT(values_of(list), ElementsAre(3, 5, 6));
        EXPECT_EQ(
            list.erase_after_and_dispose(list.begin(), list.end(), disposer),
            list.end()
        );
        EXPECT_THAT(values_of(list), ElementsAre(3));

        list.clear_and_dispose(disposer);

        EXPECT_TRUE(list.empty());

        list.clear_and_dispose(disposer);
    }

    TEST_F(dispose_tests, gets_unlinked_elements_in_order) {
        std::array<item, 4> items{1, 2, 3, 4};
        item_list list(std::from_range, items);
        std::vector<int> disposed;
        const auto disposer = [&](struct item* const element) {
            EXPECT_FALSE(element->is_linked());
            disposed.push_back(element->value);
        };

        list.remove_if_and_dispose(
            [](const struct item& x) { return x.value % 2 == 0; },
            disposer
        );
        list.clear_and_dispose(disposer);

        EXPECT_THAT(disposed, ElementsAre(2, 4, 1, 3));
    }

    TEST_F(dispose_tests, disposer_may_link_elsewhere) {
        std::array<item, 3> items{1, 2, 3};
        item_list list(std::from_range, items);
        item_list removed;

        list.clear_and_dispose([&](struct item* const element) {
            removed.push_front(*element);
        });

        EXPECT_THAT(values_of(removed), ElementsAre(3, 2, 1));

        // Also back into the same list.
        removed.clear_and_dispose([&](struct item* const element) {
            removed.push_back(*element);
        });

        EXPECT_THAT(values_of(removed), ElementsAre(3, 2, 1));
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, insert__leaves_list_unchanged) {
        std::array<item, 4> items{1, 2, 3, 4};
        item_list list(items.begin(), items.begin() + 1);
        auto throwing = items | std::views::drop(1) |
            std::views::transform([](struct item& element) -> struct item& {
                if (element.value == 4) {
                    throw std::runtime_error("item 4");
                }
                return element;
            });

        EXPECT_THROW(list.append_range(throwing), std::runtime_error);
        EXPECT_THROW(
            item_list(std::from_range, throwing),
            std::runtime_error
        );
        EXPECT_THAT(values_of(list), ElementsAre(1));
        EXPECT_FALSE(items[1].is_linked());
        EXPECT_FALSE(items[2].is_linked());
        expect_last_is_right(list);
    }

    TEST_F(exception_tests, remove_if__disposes_of_those_picked) {
        std::array<item, 4> items{1, 2, 3, 4};
        item_list list(std::from_range, items);
        std::vector<int> disposed;

        EXPECT_THROW(
            list.remove_if_and_dispose(
                [](const struct item& x) {
                    if (x.value == 3) {
                        throw std::runtime_error("item 3");
                    }
                    return x.value == 1;
                },
                [&](struct item* const x) { disposed.push_back(x->value); }
            ),
            std::runtime_error
        );
        EXPECT_THAT(disposed, ElementsAre(1));
        EXPECT_THAT(values_of(list), ElementsAre(2, 3, 4));
        EXPECT_FALSE(items[0].is_linked());
        expect_last_is_right(list);
    }

    TEST_F(exception_tests, sort_and_merge__keep_all_elements) {
        for (int limit = 0; limit < 12; ++limit) {
            std::array<item, 6> items{5, 3, 6, 1, 4, 2};
            std::array<item, 3> others{0, 3, 7};
            item_list list(std::from_range, items);
            item_list other(std::from_range, others);
            int calls = 0;
            const auto comp = [&](
                const struct item& lhs,
                const struct item& rhs
            ) {
                if (calls++ == limit) {
                    throw std::runtime_error("limit");
                }
                return lhs < rhs;
            };

            try {
                list.sort(comp);
            } catch (const std::runtime_error&) {}

            EXPECT_EQ(std::ranges::distance(list), 6);
            expect_last_is_right(list);

            list.sort();
            calls = 0;
            try {
                list.merge(other, comp);
            } catch (const std::runtime_error&) {}

            EXPECT_EQ(
                std::ranges::distance(list) + std::ranges::distance(other),
                9
            );
            expect_last_is_right(list);
            expect_last_is_right(other);
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, works_at_compile_time) {
        static_assert([] {
            std::array<item, 5> items{5, 3, 4, 1, 1};
            std::array<item, 2> others{2, 6};
            item_list list(std::from_range, items);
            item_list other(std::from_range, others);
            list.sort();
            const bool removed_one = list.unique() == 1;
            list.merge(other);
            list.rotate_left(2);
            list.reverse();
            list.erase_after(item_list::iterator_to(list.front()));
            other = std::move(list);

            // 1 2 3 4 5 6, then 3 4 5 6 1 2, then 2 1 6 5 4 3.
            const std::array<int, 5> expected{2, 6, 5, 4, 3};
            return removed_one && list.empty() &&
                std::ranges::equal(other, expected, {}, &item::value) &&
                &other.back() == &items[1] && ++other.end() == other.begin();
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, disposes_at_compile_time) {
        static_assert([] {
            item_list list;
            for (int i = 0; i < 4; ++i) {
                list.push_back(*new item(i % 2));
            }
            const std::default_delete<item> disposer;
            const auto count = list.remove_and_dispose(list.front(), disposer);
            list.clear_and_dispose(disposer);
            return count == 2 && list.empty();
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_and_erase_if) {
        std::array<item, 5> items{1, 2, 1, 3, 4};
        item_list list(std::from_range, items);

        EXPECT_EQ(containers::erase(list, item(1)), 2u);
        EXPECT_EQ(
            containers::erase_if(
                list,
                [](const struct item& x) { return x.value % 2 == 0; }
            ),
            2u
        );
        EXPECT_THAT(values_of(list), ElementsAre(3));
    }

    TEST_F(function_tests, swap__free_function) {
        std::array<item, 3> items{1, 2, 3};
        item_list lhs(items.begin(), items.begin() + 1);
        item_list rhs(items.begin() + 1, items.end());

        using std::swap;
        swap(lhs, rhs);

        EXPECT_THAT(values_of(lhs), ElementsAre(2, 3));
        EXPECT_THAT(values_of(rhs), ElementsAre(1));
    }

    TEST_F(function_tests, incomplete_element_type) {
        struct tree leaf;
        struct tree branch;
        struct tree root;
        root.children.push_back(branch);
        branch.children.push_back(leaf);

        EXPECT_EQ(&root.children.front().children.front(), &leaf);
    }

    TEST_F(function_tests, interface__matches_std) {
        // Runs the same random steps on a `std::forward_list` of ids. Each
        // item is in the list exactly when its id is in the other.
        std::deque<item> items;
        for (int id = 0; id < 30; ++id) {
            items.emplace_back(id % 7, id);
        }
        const auto value_less = [](const int lhs, const int rhs) {
            return lhs % 7 < rhs % 7;
        };
        const auto value_equal = [](const int lhs, const int rhs) {
            return lhs % 7 == rhs % 7;
        };

        item_list list;
        std::forward_list<int> ids;
        std::mt19937 random(1);
        for (int step = 0; step < 5000; ++step) {
            const int id = static_cast<int>(random() % 30);
            struct item& element = items[static_cast<std::size_t>(id)];
            const auto length = std::ranges::distance(ids);
            const auto offset =
                static_cast<std::ptrdiff_t>(random()) % (length + 1);
            const auto position = std::next(list.cbefore_begin(), offset);
            const auto id_position = std::next(ids.cbefore_begin(), offset);

            switch (random() % 14) {
            case 0:
                if (offset != length) {
                    list.erase_after(position);
                    ids.erase_after(id_position);
                }
                break;
            case 1:
                if (step % 5 == 0) {
                    list.erase_after(position, list.cend());
                    ids.erase_after(id_position, ids.cend());
                }
                break;
            case 2:
                EXPECT_EQ(
                    list.remove(element),
                    ids.remove_if([&](const int other) {
                        return value_equal(other, id);
                    })
                );
                break;
            case 3: EXPECT_EQ(list.unique(), ids.unique(value_equal)); break;
            case 4:
                list.sort();
                ids.sort(value_less);
                break;
            case 5:
                list.reverse();
                ids.reverse();
                break;
            case 6: {
                item_list tail;
                std::forward_list<int> id_tail;
                tail.splice_after(
                    tail.before_begin(),
                    list,
                    position,
                    list.end()
                );
                id_tail.splice_after(
                    id_tail.before_begin(),
                    ids,
                    id_position,
                    ids.end()
                );
                list.sort();
                tail.sort();
                ids.sort(value_less);
                id_tail.sort(value_less);
                list.merge(tail);
                ids.merge(id_tail, value_less);
                break;
            }
            default:
                if (!element.is_linked()) {
                    list.insert_after(position, element);
                    ids.insert_after(id_position, id);
                }
                break;
            }

            ASSERT_THAT(ids_of(list), ElementsAreArray(ids));
            expect_last_is_right(list);
            for (const struct item& x : items) {
                ASSERT_EQ(
                    x.is_linked(),
                    std::ranges::find(ids, x.id) != ids.end()
                );
            }
        }
    }
} // namespace containers::intrusive_circular_forward_list_testing
