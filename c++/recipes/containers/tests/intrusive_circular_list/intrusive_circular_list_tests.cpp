// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <functional>
#include <iterator>
#include <list>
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
#include "containers/intrusive_circular_list.hpp"

namespace containers::intrusive_circular_list_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_circular_list;
    using containers::intrusive_circular_list_hook;
    using ::testing::ElementsAre;
    using ::testing::IsEmpty;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class dispose_tests : public ::testing::Test {};

        class tag_tests : public ::testing::Test {};

        class circular_tests : public ::testing::Test {};

        class splice_tests : public ::testing::Test {};

        class ordering_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── Tags ────────────────────────────────────────────────────────────
        struct other_tag;

        // ── `struct item` Definition ────────────────────────────────────────
        // Compares by `value` only, so that tests can tell equal elements
        // apart by `id`.
        struct item
            : public intrusive_circular_list_hook<>,
              public intrusive_circular_list_hook<other_tag> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            // Intentionally implicit, so that arrays of these are easy to
            // write.
            constexpr item(const int value, const int id = 0) noexcept
                : value(value), id(id) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> bool {
                return lhs.value == rhs.value;
            }

            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> std::strong_ordering {
                return lhs.value <=> rhs.value;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto in_list() const noexcept -> bool {
                return this->intrusive_circular_list_hook<>::is_linked();
            }
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a list of its own type, which is incomplete at that point.
        struct tree : public intrusive_circular_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            intrusive_circular_list<struct tree> children;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_list = intrusive_circular_list<item>;

        using other_list = intrusive_circular_list<item, other_tag>;

        using items = std::vector<item>;

        // ── Functions ───────────────────────────────────────────────────────
        template<typename List>
        [[nodiscard]]
        auto values(const List& list) -> std::vector<int> {
            std::vector<int> result;
            for (const struct item& element : list) {
                result.push_back(element.value);
            }
            return result;
        }

        [[nodiscard]]
        auto ids(const item_list& list) -> std::vector<int> {
            std::vector<int> result;
            for (const struct item& element : list) {
                result.push_back(element.id);
            }
            return result;
        }

        [[nodiscard]]
        auto count_linked(const items& elements) -> std::ptrdiff_t {
            return std::ranges::count_if(elements, &item::in_list);
        }

        // Checks that the nodes are linked into one ring, the same in both
        // directions, with the right size.
        void expect_closed(const item_list& list) {
            auto it = list.end();
            for (std::size_t i = 0; i <= list.size(); ++i) {
                const auto previous = it++;

                EXPECT_EQ(std::prev(it), previous);
                EXPECT_EQ(it == list.end(), i == list.size());
            }
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::same_as<item_list::value_type, item>);
        static_assert(std::same_as<item_list::tag_type, void>);
        static_assert(std::same_as<other_list::tag_type, other_tag>);
        static_assert(std::same_as<item_list::reference, item&>);
        static_assert(std::same_as<item_list::const_reference, const item&>);
        static_assert(std::same_as<item_list::size_type, std::size_t>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, is_bidirectional_range) {
        static_assert(std::ranges::bidirectional_range<item_list>);
        static_assert(std::ranges::bidirectional_range<const item_list>);
        static_assert(std::ranges::common_range<item_list>);
        static_assert(std::ranges::sized_range<item_list>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        static_assert(std::is_nothrow_default_constructible_v<item_list>);

        const item_list list;

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(list.size(), 0U);
        EXPECT_EQ(list.begin(), list.end());
    }

    TEST_F(constructor_tests, iterator_constructor__links_objects) {
        items elements{1, 2, 3};
        const item_list list(elements.begin(), elements.end());

        EXPECT_THAT(values(list), ElementsAre(1, 2, 3));
        EXPECT_EQ(&list.front(), elements.data());
    }

    TEST_F(constructor_tests, from_range_constructor__links_objects) {
        items elements{1, 2, 3};
        const item_list list(
            std::from_range,
            elements | std::views::reverse
        );

        EXPECT_THAT(values(list), ElementsAre(3, 2, 1));
        EXPECT_EQ(&list.back(), elements.data());
    }

    TEST_F(constructor_tests, from_range_constructor__reference_wrappers) {
        struct item first(1);
        struct item second(2);
        const std::vector<std::reference_wrapper<item>> range{second, first};
        const item_list list(std::from_range, range);

        EXPECT_THAT(values(list), ElementsAre(2, 1));
        EXPECT_EQ(&list.back(), &first);
    }

    TEST_F(constructor_tests, ranges_of_copies__are_rejected) {
        // Linking a const or temporary object can't work.
        using const_range = const items&;
        using prvalue_range =
            decltype(std::views::iota(0, 3) | std::views::transform([](int i) {
                return item(i);
            }));

        static_assert(
            std::is_constructible_v<item_list, std::from_range_t, items&>
        );
        static_assert(
            !std::is_constructible_v<item_list, std::from_range_t, const_range>
        );
        static_assert(
            !std::is_constructible_v<
                item_list,
                std::from_range_t,
                prvalue_range
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, is_not_copyable) {
        static_assert(!std::is_copy_constructible_v<item_list>);
        static_assert(!std::is_copy_assignable_v<item_list>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__takes_elements) {
        static_assert(std::is_nothrow_move_constructible_v<item_list>);

        items elements{1, 2, 3};
        item_list source(std::from_range, elements);
        const auto it = source.begin();
        item_list list(std::move(source));

        EXPECT_THAT(values(list), ElementsAre(1, 2, 3));
        EXPECT_EQ(it, list.begin());
        EXPECT_THAT(values(source), IsEmpty());
        expect_closed(list);
        expect_closed(source);
    }

    TEST_F(constructor_tests, deduction_guides) {
        items elements{1, 2, 3};

        const intrusive_circular_list a(elements.begin(), elements.begin());
        const intrusive_circular_list b(std::from_range, elements);

        static_assert(std::same_as<decltype(a), const item_list>);
        static_assert(std::same_as<decltype(b), const item_list>);
        EXPECT_EQ(b.size(), 3U);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, unlinks_elements) {
        items elements{1, 2, 3};
        {
            const item_list list(std::from_range, elements);
            EXPECT_EQ(count_linked(elements), 3);
        }
        EXPECT_EQ(count_linked(elements), 0);

        const item_list again(std::from_range, elements);
        EXPECT_THAT(values(again), ElementsAre(1, 2, 3));
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment__unlinks_and_takes) {
        static_assert(std::is_nothrow_move_assignable_v<item_list>);

        items old_elements{1, 2};
        items new_elements{3, 4, 5};
        item_list list(std::from_range, old_elements);
        item_list source(std::from_range, new_elements);

        list = std::move(source);

        EXPECT_THAT(values(list), ElementsAre(3, 4, 5));
        EXPECT_TRUE(source.empty());
        EXPECT_EQ(count_linked(old_elements), 0);
        expect_closed(list);
        expect_closed(source);
    }

    TEST_F(operator_tests, move_assignment__self) {
        items elements{1, 2};
        item_list list(std::from_range, elements);
        item_list& same = list;

        list = std::move(same);

        EXPECT_THAT(values(list), ElementsAre(1, 2));
    }

    TEST_F(operator_tests, comparisons__by_value) {
        items a{1, 2, 3};
        items b{1, 2, 3};
        items c{1, 3};
        const item_list first(std::from_range, a);
        const item_list same(std::from_range, b);
        const item_list greater(std::from_range, c);

        EXPECT_TRUE(first == same);
        EXPECT_FALSE(first == greater);
        EXPECT_TRUE(first < greater);
        EXPECT_EQ(first <=> same, std::strong_ordering::equal);
        static_assert(
            !std::equality_comparable<intrusive_circular_list<tree>>
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, assign__replaces_elements) {
        items old_elements{1, 2};
        items new_elements{3, 4, 5};
        item_list list(std::from_range, old_elements);

        list.assign(new_elements.begin(), new_elements.end());
        EXPECT_THAT(values(list), ElementsAre(3, 4, 5));
        EXPECT_EQ(count_linked(old_elements), 0);

        // The new elements may be the ones already in the list.
        list.assign_range(new_elements | std::views::reverse);
        EXPECT_THAT(values(list), ElementsAre(5, 4, 3));
        expect_closed(list);
    }

    TEST_F(method_tests, iterators__walk_both_ways) {
        items elements{1, 2, 3};
        const item_list list(std::from_range, elements);
        std::vector<int> reversed;
        for (auto it = list.crbegin(); it != list.crend(); ++it) {
            reversed.push_back(it->value);
        }

        EXPECT_THAT(reversed, ElementsAre(3, 2, 1));
    }

    TEST_F(method_tests, iterator_to__finds_position) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);

        const auto it = list.iterator_to(elements[1]);
        static_assert(std::same_as<decltype(it), const item_list::iterator>);
        EXPECT_EQ(it, std::next(list.begin()));

        const auto const_it =
            item_list::iterator_to(std::as_const(elements[2]));
        static_assert(
            std::same_as<decltype(const_it), const item_list::const_iterator>
        );
        EXPECT_EQ(const_it, std::prev(list.cend()));

        list.erase(it);
        EXPECT_THAT(values(list), ElementsAre(1, 3));
    }

    TEST_F(method_tests, max_size__is_large) {
        EXPECT_GT(item_list().max_size(), 1'000'000U);
    }

    TEST_F(method_tests, front_and_back__are_the_objects) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);
        list.front().value = 9;

        EXPECT_EQ(elements.front().value, 9);
        EXPECT_EQ(&list.back(), &elements.back());
        EXPECT_EQ(&std::as_const(list).front(), &elements.front());
        EXPECT_EQ(&std::as_const(list).back(), &elements.back());
    }

    TEST_F(method_tests, push_and_pop) {
        struct item one(1);
        struct item two(2);
        struct item three(3);
        item_list list;

        list.push_back(two);
        list.push_back(three);
        list.push_front(one);
        EXPECT_THAT(values(list), ElementsAre(1, 2, 3));

        list.pop_front();
        list.pop_back();
        EXPECT_THAT(values(list), ElementsAre(2));
        EXPECT_FALSE(one.in_list());
        EXPECT_FALSE(three.in_list());
        expect_closed(list);
    }

    TEST_F(method_tests, prepend_and_append_range__keep_order) {
        items elements{3};
        items before{1, 2};
        items after{4, 5};
        item_list list(std::from_range, elements);

        list.prepend_range(before);
        list.append_range(after);

        EXPECT_THAT(values(list), ElementsAre(1, 2, 3, 4, 5));
    }

    TEST_F(method_tests, insert__returns_first_inserted) {
        items elements{1, 5};
        items middle{3, 4};
        struct item two(2);
        item_list list(std::from_range, elements);

        const auto one = list.insert(std::next(list.begin()), two);
        EXPECT_EQ(&*one, &two);

        const auto many =
            list.insert(std::next(one), middle.begin(), middle.end());
        EXPECT_EQ(&*many, middle.data());
        EXPECT_THAT(values(list), ElementsAre(1, 2, 3, 4, 5));

        const auto none =
            list.insert_range(many, std::views::empty<struct item>);
        EXPECT_EQ(none, many);
        expect_closed(list);
    }

    TEST_F(method_tests, erase__returns_next) {
        items elements{1, 2, 3, 4, 5};
        item_list list(std::from_range, elements);

        EXPECT_EQ(list.erase(list.begin())->value, 2);
        EXPECT_FALSE(elements[0].in_list());

        const auto last = std::prev(list.end());
        EXPECT_EQ(list.erase(std::next(list.begin()), last), last);
        EXPECT_THAT(values(list), ElementsAre(2, 5));
        EXPECT_EQ(count_linked(elements), 2);

        EXPECT_EQ(list.erase(last), list.end());
        EXPECT_EQ(list.erase(list.end(), list.end()), list.end());
        expect_closed(list);
    }

    TEST_F(method_tests, clear__unlinks_all) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);

        list.clear();

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(count_linked(elements), 0);
        expect_closed(list);
    }

    TEST_F(method_tests, swap__exchanges_elements) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);
        item_list other;

        list.swap(other);
        EXPECT_TRUE(list.empty());
        EXPECT_THAT(values(other), ElementsAre(1, 2, 3));

        swap(list, other);
        list.swap(list);
        EXPECT_THAT(values(list), ElementsAre(1, 2, 3));
        expect_closed(list);
        expect_closed(other);
    }

    TEST_F(method_tests, remove__own_element) {
        items elements{1, 2, 1, 3};
        item_list list(std::from_range, elements);

        EXPECT_EQ(list.remove(list.front()), 2U);
        EXPECT_THAT(values(list), ElementsAre(2, 3));
        EXPECT_EQ(count_linked(elements), 2);
    }

    TEST_F(method_tests, unique__keeps_first_of_each_run) {
        items elements{{1, 0}, {1, 1}, {2, 2}, {1, 3}, {1, 4}, {1, 5}};
        item_list list(std::from_range, elements);

        EXPECT_EQ(list.unique(), 3U);
        EXPECT_THAT(ids(list), ElementsAre(0, 2, 3));

        EXPECT_EQ(
            list.unique([](const item&, const item&) { return true; }),
            2U
        );
        list.clear();
        EXPECT_EQ(list.unique(), 0U);
    }

    TEST_F(method_tests, value_algorithms__keep_links) {
        // Assigning to an element changes its value, but not its place.
        items elements{1, 2, 3, 4};
        item_list list(std::from_range, elements);

        std::ranges::reverse(list);

        EXPECT_THAT(values(list), ElementsAre(4, 3, 2, 1));
        EXPECT_EQ(&list.front(), elements.data());
        expect_closed(list);
    }

    // ── Dispose Tests ───────────────────────────────────────────────────────
    // The sanitizers report any element that is leaked or freed twice.
    TEST_F(dispose_tests, every_operation__frees_elements) {
        item_list list;
        for (const int value : {1, 1, 2, 3, 3, 4, 5, 6, 7}) {
            list.push_back(*new item(value));
        }
        constexpr std::default_delete<item> free;

        EXPECT_EQ(list.unique_and_dispose(free), 2U);
        EXPECT_THAT(values(list), ElementsAre(1, 2, 3, 4, 5, 6, 7));

        EXPECT_EQ(list.remove_and_dispose(list.front(), free), 1U);
        EXPECT_THAT(values(list), ElementsAre(2, 3, 4, 5, 6, 7));

        const auto is_even = [](const item& element) {
            return element.value % 2 == 0;
        };
        EXPECT_EQ(list.remove_and_dispose_if(is_even, free), 3U);
        EXPECT_THAT(values(list), ElementsAre(3, 5, 7));

        EXPECT_EQ(list.erase_and_dispose(list.begin(), free)->value, 5);
        EXPECT_EQ(
            list.erase_and_dispose(list.begin(), list.end(), free),
            list.end()
        );
        EXPECT_TRUE(list.empty());

        list.push_back(*new item(8));
        list.clear_and_dispose(free);
        EXPECT_TRUE(list.empty());
        expect_closed(list);
    }

    TEST_F(dispose_tests, disposer__gets_unlinked_elements_in_order) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);
        std::vector<const item*> disposed;

        list.clear_and_dispose([&](item* const element) {
            EXPECT_FALSE(element->in_list());
            disposed.push_back(element);
        });

        EXPECT_THAT(
            disposed,
            ElementsAre(&elements[0], &elements[1], &elements[2])
        );
    }

    // ── Tag Tests ───────────────────────────────────────────────────────────
    TEST_F(tag_tests, one_object__in_several_lists) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);
        // Reading one list to fill the other works too.
        other_list other(std::from_range, list);

        other.reverse();
        EXPECT_THAT(values(list), ElementsAre(1, 2, 3));
        EXPECT_THAT(values(other), ElementsAre(3, 2, 1));

        list.erase(list.iterator_to(elements[1]));
        EXPECT_THAT(values(list), ElementsAre(1, 3));
        EXPECT_THAT(values(other), ElementsAre(3, 2, 1));
        EXPECT_FALSE(elements[1].in_list());
        EXPECT_TRUE(
            elements[1].intrusive_circular_list_hook<other_tag>::is_linked()
        );
    }

    // ── Circular Tests ──────────────────────────────────────────────────────
    TEST_F(circular_tests, end__goes_around) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);

        EXPECT_EQ(std::next(list.end()), list.begin());
        EXPECT_EQ(std::prev(list.begin()), list.end());

        list.clear();
        EXPECT_EQ(std::next(list.end()), list.end());
        EXPECT_EQ(std::prev(list.end()), list.end());
    }

    TEST_F(circular_tests, rotate__matches_std_rotate) {
        for (int size = 0; size <= 6; ++size) {
            for (int k = 0; k <= 2 * size + 1; ++k) {
                items elements;
                std::vector<int> expected;
                for (int i = 0; i < size; ++i) {
                    elements.emplace_back(i);
                    expected.push_back(i);
                }
                if (size != 0) {
                    std::ranges::rotate(
                        expected,
                        expected.begin() + k % size
                    );
                }

                item_list list(std::from_range, elements);
                list.rotate_left(static_cast<std::size_t>(k));
                EXPECT_EQ(values(list), expected);
                expect_closed(list);

                list.rotate_right(static_cast<std::size_t>(k));
                EXPECT_TRUE(std::ranges::is_sorted(list));
                expect_closed(list);
            }
        }
    }

    // ── Splice Tests ────────────────────────────────────────────────────────
    TEST_F(splice_tests, whole_list) {
        items a{1, 4};
        items b{2, 3};
        item_list list(std::from_range, a);
        item_list other(std::from_range, b);

        list.splice(std::next(list.begin()), other);
        list.splice(list.begin(), item_list());

        EXPECT_THAT(values(list), ElementsAre(1, 2, 3, 4));
        EXPECT_TRUE(other.empty());
        expect_closed(list);
        expect_closed(other);
    }

    TEST_F(splice_tests, one_element) {
        items a{1, 3};
        items b{2, 4};
        item_list list(std::from_range, a);
        item_list other(std::from_range, b);

        list.splice(std::next(list.begin()), other, other.begin());
        EXPECT_THAT(values(list), ElementsAre(1, 2, 3));
        EXPECT_THAT(values(other), ElementsAre(4));

        list.splice(list.begin(), list, std::prev(list.end()));
        EXPECT_THAT(values(list), ElementsAre(3, 1, 2));

        // Moving an element to where it already is changes nothing.
        list.splice(list.begin(), list, list.begin());
        list.splice(std::next(list.begin()), list, list.begin());
        EXPECT_THAT(values(list), ElementsAre(3, 1, 2));
        expect_closed(list);
        expect_closed(other);
    }

    TEST_F(splice_tests, range) {
        items a{1, 5};
        items b{2, 3, 4, 6};
        item_list list(std::from_range, a);
        item_list other(std::from_range, b);

        list.splice(
            std::next(list.begin()),
            other,
            other.begin(),
            std::prev(other.end())
        );
        EXPECT_THAT(values(list), ElementsAre(1, 2, 3, 4, 5));
        EXPECT_THAT(values(other), ElementsAre(6));

        list.splice(
            list.begin(),
            list,
            std::next(list.begin(), 3),
            list.end()
        );
        EXPECT_THAT(values(list), ElementsAre(4, 5, 1, 2, 3));
        expect_closed(list);
        expect_closed(other);
    }

    // ── Ordering Tests ──────────────────────────────────────────────────────
    TEST_F(ordering_tests, merge__is_stable) {
        items a{{1, 0}, {2, 1}, {3, 2}};
        items b{{1, 3}, {3, 4}, {4, 5}};
        item_list list(std::from_range, a);
        item_list other(std::from_range, b);

        list.merge(other);
        list.merge(list);

        EXPECT_THAT(ids(list), ElementsAre(0, 3, 1, 2, 4, 5));
        EXPECT_TRUE(other.empty());
        expect_closed(list);
        expect_closed(other);
    }

    TEST_F(ordering_tests, sort__matches_stable_sort) {
        std::mt19937 random(1);
        for (int size = 0; size < 70; ++size) {
            items elements;
            for (int i = 0; i < size; ++i) {
                elements.emplace_back(static_cast<int>(random() % 10), i);
            }
            items expected = elements;
            std::ranges::stable_sort(expected, std::greater<>());

            item_list list(std::from_range, elements);
            list.sort(std::greater<>());

            EXPECT_TRUE(
                std::ranges::equal(list, expected, {}, &item::id, &item::id)
            );
            expect_closed(list);
        }
    }

    TEST_F(ordering_tests, reverse) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);

        list.reverse();

        EXPECT_THAT(values(list), ElementsAre(3, 2, 1));
        expect_closed(list);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, inserting__throws) {
        items elements{1, 2};
        items added{3, 4, 5};
        item_list list(std::from_range, elements);
        auto throwing =
            added | std::views::transform([](item& element) -> item& {
                if (element.value == 5) {
                    throw std::runtime_error("no more");
                }
                return element;
            });

        EXPECT_THROW(list.append_range(throwing), std::runtime_error);

        EXPECT_THAT(values(list), ElementsAre(1, 2));
        EXPECT_EQ(count_linked(added), 0);
        expect_closed(list);
    }

    TEST_F(exception_tests, predicate__throws) {
        items elements{1, 2, 3, 4};
        item_list list(std::from_range, elements);
        int disposed = 0;

        EXPECT_THROW(
            list.remove_and_dispose_if(
                [](const item& element) {
                    if (element.value == 3) {
                        throw std::runtime_error("no more");
                    }
                    return element.value == 1;
                },
                [&](item*) { ++disposed; }
            ),
            std::runtime_error
        );

        EXPECT_EQ(disposed, 1);
        EXPECT_THAT(values(list), ElementsAre(2, 3, 4));
        expect_closed(list);
    }

    TEST_F(exception_tests, comparator__throws) {
        for (int limit = 0; limit < 12; ++limit) {
            items elements{5, 3, 6, 1, 2, 4};
            item_list list(std::from_range, elements);
            int calls = 0;
            const auto compare = [&](const item& lhs, const item& rhs) {
                if (calls++ == limit) {
                    throw std::runtime_error("no more");
                }
                return lhs < rhs;
            };

            try {
                list.sort(compare);
            } catch (const std::runtime_error&) {
                EXPECT_EQ(calls, limit + 1);
            }

            EXPECT_EQ(list.size(), 6U);
            expect_closed(list);
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, works_at_compile_time) {
        static_assert([] {
            std::array<item, 5> elements{3, 1, 2, 2, 5};
            item_list list(std::from_range, elements);
            list.sort();
            list.unique();
            list.rotate_left();
            list.reverse();
            list.erase(list.iterator_to(elements[4]));

            item_list moved(std::move(list));
            return list.empty() && moved.size() == 3 &&
                moved.front().value == 1 && moved.back().value == 2 &&
                !elements[4].in_list();
        }());

        static_assert([] {
            item_list list;
            list.push_back(*new item(1));
            list.push_front(*new item(2));
            list.clear_and_dispose(std::default_delete<item>());
            return list.empty();
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_and_erase_if) {
        items elements{1, 2, 1, 3, 4};
        item_list list(std::from_range, elements);

        EXPECT_EQ(erase(list, 1), 2U);
        EXPECT_EQ(
            erase_if(list, [](const item& e) { return e.value == 3; }),
            1U
        );
        EXPECT_THAT(values(list), ElementsAre(2, 4));
    }

    TEST_F(function_tests, incomplete_element_type) {
        struct tree leaf;
        struct tree root;
        leaf.value = 7;
        root.children.push_back(leaf);

        EXPECT_EQ(root.children.front().value, 7);
    }

    TEST_F(function_tests, random_operations__match_std_list) {
        // Makes the same changes to a `std::list` of the ids.
        items elements;
        for (int i = 0; i < 40; ++i) {
            elements.emplace_back(i % 7, i);
        }
        const auto value_of = [&](const int id) {
            return elements[static_cast<std::size_t>(id)].value;
        };
        const auto by_value = [&](const int lhs, const int rhs) {
            return value_of(lhs) < value_of(rhs);
        };

        item_list list;
        std::list<int> expected;
        std::mt19937 random(1);
        for (int step = 0; step < 5000; ++step) {
            struct item& element = elements[random() % elements.size()];
            const auto offset =
                static_cast<std::ptrdiff_t>(random() % (list.size() + 1));
            const auto position = std::next(list.begin(), offset);
            const auto expected_position = std::next(expected.begin(), offset);

            switch (random() % 8) {
            case 0:
            case 1:
            case 2:
            case 3:
                if (element.in_list()) {
                    list.erase(list.iterator_to(element));
                    expected.remove(element.id);
                } else {
                    list.insert(position, element);
                    expected.insert(expected_position, element.id);
                }
                break;
            case 4:
                if (offset != 0) {
                    list.splice(list.begin(), list, position, list.end());
                    expected.splice(
                        expected.begin(),
                        expected,
                        expected_position,
                        expected.end()
                    );
                }
                break;
            case 5:
                list.reverse();
                expected.reverse();
                break;
            case 6:
                list.sort();
                expected.sort(by_value);
                break;
            case 7: {
                item_list tail;
                std::list<int> expected_tail;
                tail.splice(tail.end(), list, position, list.end());
                expected_tail.splice(
                    expected_tail.end(),
                    expected,
                    expected_position,
                    expected.end()
                );
                tail.swap(list);
                expected_tail.swap(expected);
                list.splice(list.end(), tail);
                expected.splice(expected.end(), expected_tail);
                break;
            }
            }

            ASSERT_TRUE(std::ranges::equal(list, expected, {}, &item::id));
            ASSERT_EQ(list.size(), expected.size());
            ASSERT_EQ(
                count_linked(elements),
                static_cast<std::ptrdiff_t>(expected.size())
            );
        }
        expect_closed(list);
    }
} // namespace containers::intrusive_circular_list_testing
