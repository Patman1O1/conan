// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <functional>
#include <initializer_list>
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
#include <containers/intrusive_list.hpp>

namespace containers::intrusive_list_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_list;
    using containers::intrusive_list_hook;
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

        class splice_tests : public ::testing::Test {};

        class ordering_tests : public ::testing::Test {};

        class tag_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── `struct item` Definition ────────────────────────────────────────
        // Compared by `key` alone, so tests can see whether equal elements
        // keep their order. `live` counts objects not yet destroyed.
        struct item : public intrusive_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            static inline int live = 0;

            int key;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            item(const int key, const int id = 0) noexcept
                : key(key), id(id) {
                ++live;
            }

            item(const struct item&) = delete;

            // ── Destructor ──────────────────────────────────────────────────
            ~item() {
                EXPECT_FALSE(this->is_linked());
                --live;
            }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct item&) -> struct item& = delete;

            [[nodiscard]]
            friend auto operator==(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> bool {
                return lhs.key == rhs.key;
            }

            [[nodiscard]]
            friend auto operator<=>(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> std::strong_ordering {
                return lhs.key <=> rhs.key;
            }
        };

        // ── `struct key_and_id` Definition ──────────────────────────────────
        struct key_and_id {
            // ── Fields ──────────────────────────────────────────────────────
            int key;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            key_and_id(const int key, const int id = 0) noexcept
                : key(key), id(id) {}
        };

        // ── `class items` Definition ────────────────────────────────────────
        // Elements that stay where they are. Declare these before the lists
        // that link them.
        class items : public std::list<struct item> {
        public:
            // ── Constructors ────────────────────────────────────────────────
            items() = default;

            items(const std::initializer_list<struct key_and_id> values) {
                for (const struct key_and_id& value : values) {
                    this->emplace_back(value.key, value.id);
                }
            }
        };

        // ── `struct number` Definition ──────────────────────────────────────
        // Can be used in constant expressions.
        struct number : public intrusive_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            constexpr number(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct number&,
                const struct number&
            ) noexcept = default;
        };

        // ── `struct partial` Definition ─────────────────────────────────────
        // Has `<` but not `<=>`, so it is ordered with `<`.
        struct partial : public intrusive_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit partial(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<(
                const struct partial& lhs,
                const struct partial& rhs
            ) noexcept -> bool {
                return lhs.value < rhs.value;
            }
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a list of itself while still incomplete.
        struct tree : public intrusive_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            intrusive_list<struct tree> children;
        };

        // ── `struct by_age` Definition ──────────────────────────────────────
        struct by_age {};

        // ── `struct by_name` Definition ─────────────────────────────────────
        struct by_name {};

        // ── `struct person` Definition ──────────────────────────────────────
        // Has a base before its hooks, so the hooks' addresses differ from
        // the object's.
        struct named {
            // ── Fields ──────────────────────────────────────────────────────
            char name;
        };

        struct person : public named,
                        public intrusive_list_hook<struct by_age>,
                        public intrusive_list_hook<struct by_name> {
            // ── Fields ──────────────────────────────────────────────────────
            int age;

            // ── Constructors ────────────────────────────────────────────────
            person(const char name, const int age) noexcept
                : named{name}, age(age) {}
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_list = intrusive_list<struct item>;

        // ── Functions ───────────────────────────────────────────────────────
        // The keys of `list`, after checking that walking it backwards visits
        // the same elements and that its size is right.
        [[nodiscard]]
        auto keys(const item_list& list) -> std::vector<int> {
            std::vector<const struct item*> forwards;
            for (const struct item& element : list) {
                EXPECT_TRUE(element.is_linked());
                forwards.push_back(&element);
            }

            std::vector<const struct item*> backwards;
            for (auto it = list.rbegin(); it != list.rend(); ++it) {
                backwards.push_back(&*it);
            }
            std::ranges::reverse(backwards);
            EXPECT_EQ(forwards, backwards);
            EXPECT_EQ(forwards.size(), list.size());
            EXPECT_EQ(forwards.empty(), list.empty());

            std::vector<int> result;
            for (const struct item* const element : forwards) {
                result.push_back(element->key);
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
        auto linked_count(const items& elements) -> std::ptrdiff_t {
            return std::ranges::count_if(
                elements,
                [](const struct item& element) -> bool {
                    return element.is_linked();
                }
            );
        }

        // Fills `list` with elements it is to own.
        void fill_with_new(item_list& list, const std::vector<int>& values) {
            for (const int value : values) {
                list.push_back(*new struct item(value));
            }
        }

        constexpr std::default_delete<struct item> destroy{};
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<item_list::value_type, item>);
        static_assert(std::is_same_v<item_list::tag_type, void>);
        static_assert(
            std::is_same_v<item_list::hook_type, intrusive_list_hook<>>
        );
        static_assert(std::is_same_v<item_list::size_type, std::size_t>);
        static_assert(std::is_same_v<item_list::reference, item&>);
        static_assert(std::is_same_v<item_list::const_reference, const item&>);
        static_assert(std::is_same_v<item_list::pointer, item*>);
        static_assert(std::is_same_v<item_list::const_pointer, const item*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, is_bidirectional_and_sized_range) {
        static_assert(std::ranges::bidirectional_range<item_list>);
        static_assert(std::ranges::bidirectional_range<const item_list>);
        static_assert(std::ranges::common_range<const item_list>);
        static_assert(std::ranges::sized_range<const item_list>);
        static_assert(!std::ranges::random_access_range<item_list>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, is_movable_but_not_copyable) {
        static_assert(!std::is_copy_constructible_v<item_list>);
        static_assert(!std::is_copy_assignable_v<item_list>);
        static_assert(std::is_nothrow_default_constructible_v<item_list>);
        static_assert(std::is_nothrow_move_constructible_v<item_list>);
        static_assert(std::is_nothrow_move_assignable_v<item_list>);
        static_assert(std::is_nothrow_swappable_v<item_list>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const item_list list;
        EXPECT_THAT(keys(list), IsEmpty());
        EXPECT_EQ(list.begin(), list.end());
    }

    TEST_F(constructor_tests, iterator_constructor__links_the_objects) {
        items elements{1, 2, 3};
        const item_list list(elements.begin(), elements.end());

        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3));
        EXPECT_EQ(&list.front(), &elements.front());
    }

    TEST_F(constructor_tests, from_range_constructor__takes_references) {
        items elements{1, 2, 3};
        std::vector<std::reference_wrapper<item>> backwards(
            elements.rbegin(),
            elements.rend()
        );
        const item_list list(std::from_range, backwards);

        EXPECT_THAT(keys(list), ElementsAre(3, 2, 1));
    }

    TEST_F(constructor_tests, ranges_of_other_things__are_rejected) {
        // Neither constant objects nor temporaries can be linked
        static_assert(
            !std::is_constructible_v<
                item_list,
                std::from_range_t,
                const items&
            >
        );
        static_assert(
            !std::is_constructible_v<
                intrusive_list<number>,
                std::from_range_t,
                std::vector<int>&
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__takes_elements) {
        items elements{1, 2, 3};
        item_list source(std::from_range, elements);
        const auto second = std::next(source.begin());
        item_list moved(std::move(source));

        EXPECT_THAT(keys(moved), ElementsAre(1, 2, 3));
        EXPECT_THAT(keys(source), IsEmpty());
        EXPECT_EQ(std::next(moved.begin()), second);

        // Both are still usable, including when moving from an empty list
        source.splice(source.end(), moved, second);
        EXPECT_THAT(keys(source), ElementsAre(2));
        EXPECT_THAT(keys(moved), ElementsAre(1, 3));

        item_list empty;
        const item_list from_empty(std::move(empty));
        EXPECT_THAT(keys(from_empty), IsEmpty());
    }

    TEST_F(constructor_tests, deduction_guides) {
        std::array<number, 2> numbers{1, 2};
        {
            const intrusive_list list(numbers.begin(), numbers.end());
            static_assert(
                std::is_same_v<decltype(list), const intrusive_list<number>>
            );
        }
        const intrusive_list list(std::from_range, numbers);
        static_assert(
            std::is_same_v<decltype(list), const intrusive_list<number>>
        );
        EXPECT_EQ(list.size(), 2U);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, unlinks_but_keeps_objects) {
        items elements{1, 2, 3};
        const int live = item::live;
        {
            const item_list list(std::from_range, elements);
            EXPECT_EQ(linked_count(elements), 3);
        }
        EXPECT_EQ(linked_count(elements), 0);
        EXPECT_EQ(item::live, live);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment__unlinks_old_elements) {
        items old_elements{1, 2};
        items new_elements{3, 4, 5};
        item_list list(std::from_range, old_elements);
        item_list source(std::from_range, new_elements);
        list = std::move(source);

        EXPECT_THAT(keys(list), ElementsAre(3, 4, 5));
        EXPECT_THAT(keys(source), IsEmpty());
        EXPECT_EQ(linked_count(old_elements), 0);

        item_list& self = list;
        list = std::move(self);
        EXPECT_THAT(keys(list), ElementsAre(3, 4, 5));
    }

    TEST_F(operator_tests, comparisons__are_by_value) {
        items a{1, 2};
        items b{1, 2};
        items c{1, 3};
        const item_list lhs(std::from_range, a);
        const item_list same(std::from_range, b);
        const item_list greater(std::from_range, c);

        EXPECT_TRUE(lhs == same);
        EXPECT_FALSE(lhs == greater);
        EXPECT_FALSE(lhs == item_list());
        EXPECT_TRUE(lhs < greater);
        EXPECT_TRUE(item_list() < lhs);
        EXPECT_EQ(lhs <=> same, std::strong_ordering::equal);
    }

    TEST_F(operator_tests, comparisons__need_only_less_than) {
        partial one(1);
        partial two(2);
        intrusive_list<partial> lhs;
        intrusive_list<partial> rhs;
        lhs.push_back(one);
        rhs.push_back(two);

        EXPECT_EQ(lhs <=> rhs, std::weak_ordering::less);
        static_assert(!std::equality_comparable<intrusive_list<partial>>);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, assign__replaces_elements) {
        items elements{1, 2, 3, 4};
        item_list list(std::from_range, elements);

        // The new elements may include old ones
        list.assign(std::next(elements.begin()), std::prev(elements.end()));
        EXPECT_THAT(keys(list), ElementsAre(2, 3));
        EXPECT_EQ(linked_count(elements), 2);

        list.assign_range(elements | std::views::reverse);
        EXPECT_THAT(keys(list), ElementsAre(4, 3, 2, 1));
    }

    TEST_F(method_tests, push_and_pop__both_ends) {
        item one(1);
        item two(2);
        item three(3);
        item_list list;
        list.push_back(two);
        list.push_front(one);
        list.push_back(three);

        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3));
        EXPECT_EQ(&list.front(), &one);
        EXPECT_EQ(&std::as_const(list).back(), &three);

        list.pop_front();
        EXPECT_THAT(keys(list), ElementsAre(2, 3));
        list.pop_back();
        EXPECT_THAT(keys(list), ElementsAre(2));
        list.pop_back();
        EXPECT_THAT(keys(list), IsEmpty());

        // An element that was removed can be linked again
        list.push_back(one);
        EXPECT_THAT(keys(list), ElementsAre(1));
    }

    TEST_F(method_tests, iterator_to__finds_elements) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);
        item& middle = *std::next(elements.begin());

        const auto it = item_list::iterator_to(middle);
        static_assert(std::is_same_v<decltype(it), const item_list::iterator>);
        EXPECT_EQ(it, std::next(list.begin()));

        const auto const_it = list.iterator_to(std::as_const(middle));
        static_assert(
            std::is_same_v<decltype(const_it), const item_list::const_iterator>
        );
        EXPECT_EQ(const_it, it);

        list.erase(it);
        EXPECT_THAT(keys(list), ElementsAre(1, 3));
    }

    TEST_F(method_tests, insert__returns_first_inserted) {
        items elements{1, 5};
        items more{2, 3, 4};
        item zero(0);
        item_list list(std::from_range, elements);

        const auto first = list.insert(list.cbegin(), zero);
        EXPECT_EQ(first, list.begin());
        const auto it = list.insert(
            std::prev(list.cend()),
            more.begin(),
            more.end()
        );
        EXPECT_EQ(it->key, 2);
        EXPECT_THAT(keys(list), ElementsAre(0, 1, 2, 3, 4, 5));
        EXPECT_EQ(list.insert(it, more.end(), more.end()), it);
    }

    TEST_F(method_tests, ranges__keep_order) {
        items front{1, 2};
        items middle{3, 4};
        items back{5, 6};
        item_list list;
        list.append_range(back);
        list.prepend_range(front);
        const auto it = list.insert_range(
            list.iterator_to(back.front()),
            middle
        );

        EXPECT_EQ(it->key, 3);
        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3, 4, 5, 6));
    }

    TEST_F(method_tests, erase__returns_next) {
        items elements{1, 2, 3, 4, 5};
        item_list list(std::from_range, elements);

        auto it = list.erase(list.cbegin());
        EXPECT_EQ(it->key, 2);
        it = list.erase(it, std::prev(list.cend()));
        EXPECT_EQ(it->key, 5);
        EXPECT_THAT(keys(list), ElementsAre(5));
        EXPECT_EQ(list.erase(it, it), it);
        EXPECT_EQ(list.erase(it), list.end());
        EXPECT_EQ(linked_count(elements), 0);
    }

    TEST_F(method_tests, clear__unlinks_everything) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);
        list.clear();

        EXPECT_THAT(keys(list), IsEmpty());
        EXPECT_EQ(linked_count(elements), 0);
        list.clear();
        list.append_range(elements);
        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3));
    }

    TEST_F(method_tests, swap__with_empty_and_full) {
        items elements{1, 2};
        items others{3};
        item_list lhs(std::from_range, elements);
        item_list rhs;

        lhs.swap(rhs);
        EXPECT_THAT(keys(lhs), IsEmpty());
        EXPECT_THAT(keys(rhs), ElementsAre(1, 2));

        lhs.append_range(others);
        swap(lhs, rhs);
        EXPECT_THAT(keys(lhs), ElementsAre(1, 2));
        EXPECT_THAT(keys(rhs), ElementsAre(3));
    }

    TEST_F(method_tests, max_size__is_large) {
        EXPECT_GT(item_list().max_size(), 1'000'000U);
    }

    TEST_F(method_tests, remove__value_may_be_an_element) {
        items elements{1, 2, 1, 3, 1};
        item_list list(std::from_range, elements);

        EXPECT_EQ(list.remove(list.front()), 3U);
        EXPECT_THAT(keys(list), ElementsAre(2, 3));
        EXPECT_EQ(linked_count(elements), 2);
        EXPECT_EQ(list.remove_if([](const item&) { return false; }), 0U);
        EXPECT_EQ(list.remove_if([](const item&) { return true; }), 2U);
        EXPECT_THAT(keys(list), IsEmpty());
    }

    TEST_F(method_tests, unique__keeps_first_of_each_run) {
        items elements{{1, 0}, {1, 1}, {2, 2}, {1, 3}, {1, 4}, {1, 5}};
        item_list list(std::from_range, elements);

        EXPECT_EQ(list.unique(), 3U);
        EXPECT_THAT(ids(list), ElementsAre(0, 2, 3));
        EXPECT_EQ(
            list.unique([](const item& later, const item& earlier) {
                return later.key == earlier.key + 1;
            }),
            1U
        );
        EXPECT_THAT(ids(list), ElementsAre(0, 3));
        EXPECT_EQ(item_list().unique(), 0U);
    }

    TEST_F(method_tests, reverse) {
        items elements{1, 2, 3, 4};
        item_list list;
        list.reverse();
        EXPECT_THAT(keys(list), IsEmpty());

        list.append_range(elements);
        list.reverse();
        EXPECT_THAT(keys(list), ElementsAre(4, 3, 2, 1));
    }

    // ── Dispose Tests ───────────────────────────────────────────────────────
    TEST_F(dispose_tests, every_method__can_destroy) {
        const int live = item::live;
        item_list list;
        fill_with_new(list, {1, 2, 2, 3, 4, 4, 5, 6, 7, 8, 9});

        list.pop_front_and_dispose(destroy);
        EXPECT_EQ(list.unique_and_dispose(destroy), 2U);
        EXPECT_THAT(keys(list), ElementsAre(2, 3, 4, 5, 6, 7, 8, 9));
        EXPECT_EQ(item::live, live + 8);

        list.pop_back_and_dispose(destroy);
        EXPECT_EQ(list.remove_and_dispose(list.front(), destroy), 1U);
        EXPECT_EQ(
            list.remove_and_dispose_if(
                [](const item& element) { return element.key == 5; },
                destroy
            ),
            1U
        );
        EXPECT_THAT(keys(list), ElementsAre(3, 4, 6, 7, 8));

        EXPECT_EQ(list.erase_and_dispose(list.cbegin(), destroy)->key, 4);
        const auto it = list.erase_and_dispose(
            list.cbegin(),
            std::prev(list.cend()),
            destroy
        );
        EXPECT_EQ(it->key, 8);
        EXPECT_EQ(item::live, live + 1);

        list.clear_and_dispose(destroy);
        EXPECT_THAT(keys(list), IsEmpty());
        EXPECT_EQ(item::live, live);
    }

    TEST_F(dispose_tests, disposer__gets_unlinked_elements_in_order) {
        items elements{1, 2, 3};
        item_list list(std::from_range, elements);
        std::vector<int> disposed;
        list.clear_and_dispose([&](item* const element) {
            EXPECT_FALSE(element->is_linked());
            disposed.push_back(element->key);
            EXPECT_EQ(list.size() + disposed.size(), 3U);
        });

        EXPECT_THAT(disposed, ElementsAre(1, 2, 3));
    }

    // ── Splice Tests ────────────────────────────────────────────────────────
    TEST_F(splice_tests, whole_list) {
        items elements{1, 4};
        items others{2, 3};
        item_list list(std::from_range, elements);
        item_list other(std::from_range, others);

        list.splice(std::prev(list.cend()), other);
        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3, 4));
        EXPECT_THAT(keys(other), IsEmpty());

        list.splice(list.cend(), std::move(other));
        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3, 4));
    }

    TEST_F(splice_tests, one_element) {
        items elements{1, 2, 3};
        items others{4, 5};
        item_list list(std::from_range, elements);
        item_list other(std::from_range, others);

        list.splice(list.cbegin(), other, std::prev(other.cend()));
        EXPECT_THAT(keys(list), ElementsAre(5, 1, 2, 3));
        EXPECT_THAT(keys(other), ElementsAre(4));

        // Within a list, also to where the element already is
        list.splice(list.cend(), list, list.cbegin());
        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3, 5));
        list.splice(list.cbegin(), list, list.cbegin());
        list.splice(std::next(list.cbegin()), list, list.cbegin());
        EXPECT_THAT(keys(list), ElementsAre(1, 2, 3, 5));
    }

    TEST_F(splice_tests, range) {
        items elements{1, 2, 3, 4};
        items others{5, 6, 7};
        item_list list(std::from_range, elements);
        item_list other(std::from_range, others);

        list.splice(
            list.cbegin(),
            other,
            std::next(other.cbegin()),
            other.cend()
        );
        EXPECT_THAT(keys(list), ElementsAre(6, 7, 1, 2, 3, 4));
        EXPECT_THAT(keys(other), ElementsAre(5));

        list.splice(
            list.cend(),
            list,
            list.cbegin(),
            std::next(list.cbegin(), 3)
        );
        EXPECT_THAT(keys(list), ElementsAre(2, 3, 4, 6, 7, 1));
        list.splice(list.cbegin(), other, other.cend(), other.cend());
        EXPECT_EQ(list.size(), 6U);
    }

    // ── Ordering Tests ──────────────────────────────────────────────────────
    TEST_F(ordering_tests, merge__is_stable) {
        items elements{{1, 0}, {2, 1}, {4, 2}};
        items others{{0, 3}, {2, 4}, {4, 5}, {5, 6}};
        item_list list(std::from_range, elements);
        item_list other(std::from_range, others);

        list.merge(other);
        EXPECT_THAT(keys(list), ElementsAre(0, 1, 2, 2, 4, 4, 5));
        EXPECT_THAT(ids(list), ElementsAre(3, 0, 1, 4, 2, 5, 6));
        EXPECT_THAT(keys(other), IsEmpty());

        list.merge(list);
        list.merge(item_list());
        EXPECT_EQ(list.size(), 7U);
    }

    TEST_F(ordering_tests, merge__with_comparator) {
        items elements{5, 3, 1};
        items others{4, 2};
        item_list list(std::from_range, elements);
        list.merge(item_list(std::from_range, others), std::greater<>());
        EXPECT_THAT(keys(list), ElementsAre(5, 4, 3, 2, 1));
    }

    TEST_F(ordering_tests, sort__matches_stable_sort) {
        std::mt19937 engine(42);
        std::uniform_int_distribution<int> distribution(0, 20);
        for (int size = 0; size < 70; ++size) {
            items elements;
            std::vector<std::pair<int, int>> expected;
            for (int id = 0; id < size; ++id) {
                const int key = distribution(engine);
                elements.emplace_back(key, id);
                expected.emplace_back(key, id);
            }

            item_list list(std::from_range, elements);
            list.sort();
            std::ranges::sort(expected);

            std::vector<std::pair<int, int>> sorted;
            for (const item& element : list) {
                sorted.emplace_back(element.key, element.id);
            }
            EXPECT_EQ(sorted, expected);
            EXPECT_EQ(keys(list).size(), elements.size());
        }
    }

    // ── Tag Tests ───────────────────────────────────────────────────────────
    TEST_F(tag_tests, one_object_in_two_lists) {
        std::list<person> people;
        people.emplace_back('b', 30);
        people.emplace_back('a', 40);
        people.emplace_back('c', 20);

        intrusive_list<person, by_age> ages(std::from_range, people);
        intrusive_list<person, by_name> names(std::from_range, people);
        ages.sort(
            [](const person& lhs, const person& rhs) {
                return lhs.age < rhs.age;
            }
        );
        names.sort(
            [](const person& lhs, const person& rhs) {
                return lhs.name < rhs.name;
            }
        );

        std::vector<char> by_ages;
        for (const person& element : ages) {
            by_ages.push_back(element.name);
        }
        std::vector<char> by_names;
        for (const person& element : names) {
            by_names.push_back(element.name);
        }
        EXPECT_THAT(by_ages, ElementsAre('c', 'b', 'a'));
        EXPECT_THAT(by_names, ElementsAre('a', 'b', 'c'));

        // Going from one list to the other
        person& youngest = ages.front();
        EXPECT_EQ(names.iterator_to(youngest), std::prev(names.end()));
        ages.pop_front();
        EXPECT_EQ(names.size(), 3U);
        EXPECT_TRUE(youngest.intrusive_list_hook<by_name>::is_linked());
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, insert_range__leaves_list_unchanged) {
        items elements{1, 2};
        items others{3, 4, 5};
        item_list list(std::from_range, elements);
        auto throwing = others | std::views::transform(
            [](item& element) -> item& {
                if (element.key == 5) {
                    throw std::runtime_error("throwing");
                }
                return element;
            }
        );

        EXPECT_THROW(
            list.insert_range(list.cbegin(), throwing),
            std::runtime_error
        );
        EXPECT_THAT(keys(list), ElementsAre(1, 2));
        EXPECT_EQ(linked_count(others), 0);
        EXPECT_THROW(
            item_list(std::from_range, throwing),
            std::runtime_error
        );
        EXPECT_EQ(linked_count(others), 0);
    }

    TEST_F(exception_tests, predicate__disposes_of_those_removed) {
        const int live = item::live;
        item_list list;
        fill_with_new(list, {1, 2, 3, 4});

        EXPECT_THROW(
            list.remove_and_dispose_if(
                [](const item& element) -> bool {
                    if (element.key == 3) {
                        throw std::runtime_error("throwing");
                    }
                    return element.key == 1;
                },
                destroy
            ),
            std::runtime_error
        );
        EXPECT_THAT(keys(list), ElementsAre(2, 3, 4));
        EXPECT_EQ(item::live, live + 3);
        list.clear_and_dispose(destroy);
    }

    TEST_F(exception_tests, comparator__loses_no_element) {
        items elements{4, 3, 2, 1, 8, 7, 6, 5};
        for (int calls = 1; calls < 12; ++calls) {
            item_list list(std::from_range, elements);
            int left = calls;
            EXPECT_THROW(
                list.sort([&](const item& lhs, const item& rhs) -> bool {
                    if (--left == 0) {
                        throw std::runtime_error("throwing");
                    }
                    return lhs < rhs;
                }),
                std::runtime_error
            );
            EXPECT_THAT(
                keys(list),
                ::testing::UnorderedElementsAre(1, 2, 3, 4, 5, 6, 7, 8)
            );
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, works_at_compile_time) {
        constexpr auto works = []() -> bool {
            std::array<number, 5> numbers{3, 1, 2, 3, 5};
            intrusive_list<number> list(std::from_range, numbers);
            list.sort();
            list.unique();
            list.reverse();
            list.erase(list.iterator_to(numbers[4]));

            intrusive_list<number> moved(std::move(list));
            list.splice(list.cend(), moved, moved.cbegin());
            list.merge(moved, std::greater<>());

            int disposed = 0;
            const bool in_order = std::ranges::equal(
                list,
                std::array{3, 2, 1},
                {},
                [](const number& element) { return element.value; }
            );
            list.clear_and_dispose([&](number*) { ++disposed; });
            return in_order && disposed == 3 && !numbers[0].is_linked();
        };
        static_assert(works());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_and_erase_if) {
        items elements{1, 2, 3, 2, 5};
        item_list list(std::from_range, elements);

        EXPECT_EQ(erase(list, item(2)), 2U);
        EXPECT_EQ(
            erase_if(list, [](const item& element) {
                return element.key > 3;
            }),
            1U
        );
        EXPECT_THAT(keys(list), ElementsAre(1, 3));
    }

    TEST_F(function_tests, incomplete_element_type) {
        tree leaf;
        tree root;
        root.children.push_back(leaf);

        EXPECT_TRUE(leaf.is_linked());
        EXPECT_FALSE(root.is_linked());
        EXPECT_EQ(root.children.size(), 1U);
    }
} // namespace containers::intrusive_list_testing
