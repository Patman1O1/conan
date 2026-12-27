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
#include <containers/intrusive_forward_list.hpp>

namespace containers::intrusive_forward_list_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::intrusive_forward_list;

    using containers::intrusive_forward_list_hook;

    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class layout_tests : public ::testing::Test {};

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

        class random_tests : public ::testing::Test {};

        // ── Tags ────────────────────────────────────────────────────────────
        struct other_tag;

        // ── `struct item` Definition ────────────────────────────────────────
        // Ordered by `value` alone, so tests can use `id` to see whether
        // equal elements keep their order. `live` counts objects not yet
        // destroyed.
        struct item :
            public intrusive_forward_list_hook<>,
            public intrusive_forward_list_hook<other_tag> {
            // ── Fields ──────────────────────────────────────────────────────
            static inline int live = 0;

            int value;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            item(const int value, const int id = 0) noexcept
                : value(value), id(id) { ++live; }

            item(const struct item& other) noexcept
                : intrusive_forward_list_hook<>(other),
                  intrusive_forward_list_hook<other_tag>(other),
                  value(other.value),
                  id(other.id) { ++live; }

            // ── Destructor ──────────────────────────────────────────────────
            ~item() { --live; }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct item&) -> struct item& = default;

            [[nodiscard]]
            friend auto operator==(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> bool { return lhs.value == rhs.value; }

            [[nodiscard]]
            friend auto operator<=>(
                const struct item& lhs,
                const struct item& rhs
            ) noexcept -> std::strong_ordering {
                return lhs.value <=> rhs.value;
            }

            // ── Methods ─────────────────────────────────────────────────────
            // Whether the object is in a list with the default tag.
            [[nodiscard]]
            auto linked() const noexcept -> bool {
                return this->intrusive_forward_list_hook<>::is_linked();
            }
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a list of itself while still incomplete.
        struct tree : public intrusive_forward_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            intrusive_forward_list<struct tree> children;
        };

        // ── `struct less_only` Definition ───────────────────────────────────
        // Has `<` but not `<=>`, so it is ordered with `<`.
        struct less_only : public intrusive_forward_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit less_only(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<(
                const struct less_only& lhs,
                const struct less_only& rhs
            ) noexcept -> bool { return lhs.value < rhs.value; }
        };

        // ── `struct uncompared` Definition ──────────────────────────────────
        struct uncompared : public intrusive_forward_list_hook<> {};

        // ── `struct number` Definition ──────────────────────────────────────
        // Usable in constant expressions.
        struct number : public intrusive_forward_list_hook<> {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            constexpr number(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<=>(
                const struct number&,
                const struct number&
            ) noexcept -> std::strong_ordering = default;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using item_list = intrusive_forward_list<item>;

        using items = std::vector<item>;

        // ── Functions ───────────────────────────────────────────────────────
        template<typename List>
        [[nodiscard]]
        auto values_of(const List& list) -> std::vector<int> {
            std::vector<int> values;
            for (const auto& element : list) {
                values.push_back(element.value);
            }
            return values;
        }

        [[nodiscard]]
        auto ids_of(const item_list& list) -> std::vector<int> {
            std::vector<int> ids;
            for (const auto& element : list) {
                ids.push_back(element.id);
            }
            return ids;
        }

        // How many of `values` are in a list.
        [[nodiscard]]
        auto linked_in(const items& values) -> std::ptrdiff_t {
            return std::ranges::count_if(values, &item::linked);
        }

        // A list of new elements, for tests with a disposer.
        [[nodiscard]]
        auto make_owned(const std::vector<int>& values) -> item_list {
            item_list list;
            for (const int value : std::views::reverse(values)) {
                list.push_front(*new item(value));
            }
            return list;
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<item_list::value_type, item>);
        static_assert(std::is_same_v<item_list::tag_type, void>);
        static_assert(
            std::is_same_v<
                item_list::hook_type,
                intrusive_forward_list_hook<>
            >
        );
        static_assert(std::is_same_v<item_list::size_type, std::size_t>);
        static_assert(
            std::is_same_v<item_list::difference_type, std::ptrdiff_t>
        );
        static_assert(std::is_same_v<item_list::reference, item&>);
        static_assert(std::is_same_v<item_list::const_reference, const item&>);
        static_assert(std::is_same_v<item_list::pointer, item*>);
        static_assert(std::is_same_v<item_list::const_pointer, const item*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, is_forward_range) {
        static_assert(std::ranges::forward_range<item_list>);
        static_assert(std::ranges::forward_range<const item_list>);
        static_assert(!std::ranges::bidirectional_range<item_list>);
        static_assert(!std::ranges::sized_range<item_list>);

        SUCCEED();
    }

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, is_one_pointer) {
        static_assert(sizeof(item_list) == sizeof(void*));

        SUCCEED();
    }

    TEST_F(layout_tests, element_type_may_be_incomplete) {
        struct tree child;
        struct tree root;
        root.children.push_front(child);

        EXPECT_EQ(&root.children.front(), &child);
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const item_list list;

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(list.begin(), list.end());
        static_assert(std::is_nothrow_default_constructible_v<item_list>);
    }

    TEST_F(constructor_tests, iterator_constructor__links_the_objects) {
        items values{1, 2, 3};
        const item_list list(values.begin(), values.end());

        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3));
        EXPECT_EQ(&list.front(), &values.front());
        EXPECT_EQ(linked_in(values), 3);
    }

    TEST_F(constructor_tests, from_range_constructor) {
        items values{1, 2, 3, 4};
        const item_list list(
            std::from_range,
            values | std::views::filter([](const struct item& element) {
                return element.value % 2 == 0;
            })
        );

        EXPECT_THAT(values_of(list), ElementsAre(2, 4));
        EXPECT_EQ(linked_in(values), 2);
    }

    TEST_F(constructor_tests, from_range_constructor__of_references) {
        struct item a(1);
        struct item b(2);
        const std::array<std::reference_wrapper<item>, 2> order{b, a};
        const std::vector<item*> pointers{&b, &a};

        {
            const item_list list(std::from_range, order);
            EXPECT_THAT(values_of(list), ElementsAre(2, 1));
        }

        const item_list list(
            std::from_range,
            pointers | std::views::transform([](item* const p) -> item& {
                return *p;
            })
        );
        EXPECT_THAT(values_of(list), ElementsAre(2, 1));
    }

    TEST_F(constructor_tests, from_range_constructor__constraints) {
        // Const elements, temporary containers and made-up values can't be
        // linked.
        static_assert(
            std::constructible_from<item_list, std::from_range_t, items&>
        );
        static_assert(
            !std::constructible_from<
                item_list,
                std::from_range_t,
                const items&
            >
        );
        static_assert(
            !std::constructible_from<item_list, std::from_range_t, items>
        );
        static_assert(
            !std::constructible_from<
                item_list,
                std::from_range_t,
                std::vector<int>&
            >
        );
        static_assert(
            !std::constructible_from<
                item_list,
                items::const_iterator,
                items::const_iterator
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
        items values{1, 2};
        item_list src_list(std::from_range, values);
        const auto it = src_list.begin();

        const item_list dst_list = std::move(src_list);

        // Iterators follow their elements into the new list.
        EXPECT_EQ(dst_list.begin(), it);
        EXPECT_THAT(values_of(dst_list), ElementsAre(1, 2));
        EXPECT_TRUE(src_list.empty());
        static_assert(std::is_nothrow_move_constructible_v<item_list>);
    }

    TEST_F(constructor_tests, deduction_guides) {
        std::vector<number> values{1, 2};
        {
            const intrusive_forward_list list(values.begin(), values.end());
            static_assert(
                std::is_same_v<
                    decltype(list),
                    const intrusive_forward_list<number>
                >
            );
        }
        const intrusive_forward_list list(std::from_range, values);
        static_assert(
            std::is_same_v<
                decltype(list),
                const intrusive_forward_list<number>
            >
        );

        EXPECT_THAT(values_of(list), ElementsAre(1, 2));
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, unlinks_without_destroying) {
        items values{1, 2, 3};
        const int live = item::live;
        {
            const item_list list(std::from_range, values);
            EXPECT_EQ(linked_in(values), 3);
        }

        EXPECT_EQ(linked_in(values), 0);
        EXPECT_EQ(item::live, live);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, move_assignment__unlinks_old_elements) {
        items old_values{1, 2};
        items new_values{3};
        item_list dst_list(std::from_range, old_values);
        item_list src_list(std::from_range, new_values);

        dst_list = std::move(src_list);

        EXPECT_THAT(values_of(dst_list), ElementsAre(3));
        EXPECT_TRUE(src_list.empty());
        EXPECT_EQ(linked_in(old_values), 0);
        static_assert(std::is_nothrow_move_assignable_v<item_list>);
    }

    TEST_F(operator_tests, move_assignment__self) {
        items values{1, 2};
        item_list list(std::from_range, values);
        item_list& same = list;

        list = std::move(same);

        EXPECT_THAT(values_of(list), ElementsAre(1, 2));
    }

    TEST_F(operator_tests, equal_and_order) {
        items a_values{1, 2};
        items b_values{1, 2};
        items c_values{1, 3};
        const item_list a(std::from_range, a_values);
        const item_list b(std::from_range, b_values);
        const item_list c(std::from_range, c_values);
        const item_list empty;

        EXPECT_TRUE(a == b);
        EXPECT_FALSE(a == c);
        EXPECT_FALSE(a == empty);
        EXPECT_TRUE(a < c);
        EXPECT_TRUE(empty < a);
        EXPECT_EQ(a <=> b, std::strong_ordering::equal);
    }

    TEST_F(operator_tests, order__uses_less_without_three_way) {
        struct less_only one(1);
        struct less_only two(2);
        intrusive_forward_list<less_only> a;
        intrusive_forward_list<less_only> b;
        a.push_front(one);
        b.push_front(two);

        EXPECT_TRUE(a < b);
        static_assert(
            std::is_same_v<decltype(a <=> b), std::weak_ordering>
        );
    }

    TEST_F(operator_tests, comparison__needs_comparable_elements) {
        static_assert(
            !std::equality_comparable<intrusive_forward_list<uncompared>>
        );

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, iterator_to) {
        items values{1, 2, 3};
        item_list list(std::from_range, values);

        const auto it = list.iterator_to(values[1]);
        EXPECT_EQ(it, std::next(list.begin()));

        list.erase_after(it);
        EXPECT_THAT(values_of(list), ElementsAre(1, 2));

        const auto const_it = item_list::iterator_to(std::as_const(values[0]));
        EXPECT_EQ(const_it, list.cbegin());
        static_assert(
            std::is_same_v<decltype(const_it), const item_list::const_iterator>
        );
    }

    TEST_F(method_tests, assign__may_reuse_elements) {
        items values{1, 2, 3};
        item_list list(std::from_range, values);

        list.assign_range(values | std::views::reverse);
        EXPECT_THAT(values_of(list), ElementsAre(3, 2, 1));

        list.assign(values.begin(), values.begin() + 1);
        EXPECT_THAT(values_of(list), ElementsAre(1));
        EXPECT_EQ(linked_in(values), 1);
    }

    TEST_F(method_tests, before_begin) {
        items values{1};
        item_list list(std::from_range, values);

        EXPECT_EQ(std::next(list.before_begin()), list.begin());
        EXPECT_EQ(std::next(list.cbefore_begin()), list.cbegin());
        EXPECT_EQ(std::as_const(list).before_begin(), list.cbefore_begin());
    }

    TEST_F(method_tests, max_size) {
        const item_list list;

        EXPECT_GT(list.max_size(), 1'000'000u);
    }

    TEST_F(method_tests, push_and_pop_front) {
        struct item a(1);
        struct item b(2);
        item_list list;

        list.push_front(a);
        list.push_front(b);
        EXPECT_THAT(values_of(list), ElementsAre(2, 1));
        EXPECT_EQ(&list.front(), &b);

        list.pop_front();
        EXPECT_EQ(&std::as_const(list).front(), &a);
        EXPECT_FALSE(b.linked());

        // A removed element can be inserted again.
        list.push_front(b);
        EXPECT_THAT(values_of(list), ElementsAre(2, 1));
    }

    TEST_F(method_tests, prepend_range) {
        items values{1, 2, 3};
        item_list list;
        list.push_front(values[2]);

        list.prepend_range(values | std::views::take(2));
        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3));
    }

    TEST_F(method_tests, insert_after__returns_last_inserted) {
        items values{1, 2, 3, 4, 5};
        item_list list;

        auto it = list.insert_after(list.before_begin(), values[0]);
        EXPECT_EQ(it->value, 1);

        it = list.insert_after(it, values.begin() + 2, values.begin() + 4);
        EXPECT_EQ(it->value, 4);

        it = list.insert_after(it, values.end(), values.end());
        EXPECT_EQ(it->value, 4);

        it = list.insert_range_after(it, values | std::views::drop(4));
        EXPECT_EQ(it->value, 5);

        list.insert_after(list.begin(), values[1]);
        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3, 4, 5));
    }

    TEST_F(method_tests, erase_after) {
        items values{1, 2, 3, 4, 5};
        item_list list(std::from_range, values);

        EXPECT_EQ(list.erase_after(list.begin())->value, 3);
        EXPECT_FALSE(values[1].linked());

        const auto last = list.iterator_to(values[4]);
        EXPECT_EQ(list.erase_after(list.begin(), last), last);
        EXPECT_THAT(values_of(list), ElementsAre(1, 5));

        // Empty ranges.
        EXPECT_EQ(list.erase_after(last, last), last);
        EXPECT_EQ(list.erase_after(last, list.end()), list.end());

        EXPECT_EQ(
            list.erase_after(list.before_begin(), list.end()),
            list.end()
        );
        EXPECT_TRUE(list.empty());
        EXPECT_EQ(linked_in(values), 0);
    }

    TEST_F(method_tests, clear_and_swap) {
        items a_values{1, 2};
        items b_values{3};
        item_list a(std::from_range, a_values);
        item_list b(std::from_range, b_values);

        a.swap(b);
        EXPECT_THAT(values_of(a), ElementsAre(3));
        EXPECT_THAT(values_of(b), ElementsAre(1, 2));

        b.clear();
        EXPECT_TRUE(b.empty());
        EXPECT_EQ(linked_in(a_values), 0);
    }

    TEST_F(method_tests, remove__value_may_be_an_element) {
        items values{1, 2, 1, 3, 1};
        item_list list(std::from_range, values);

        EXPECT_EQ(list.remove(list.front()), 3u);
        EXPECT_THAT(values_of(list), ElementsAre(2, 3));
        EXPECT_EQ(linked_in(values), 2);
        EXPECT_EQ(list.remove(9), 0u);
    }

    TEST_F(method_tests, remove_if) {
        items values{1, 2, 3, 4};
        item_list list(std::from_range, values);

        // As in `std::forward_list`, the element passed isn't const.
        EXPECT_EQ(
            list.remove_if([](struct item& x) { return x.value > 2; }),
            2u
        );
        EXPECT_THAT(values_of(list), ElementsAre(1, 2));
    }

    TEST_F(method_tests, unique) {
        items values{1, 1, 2, 2, 2, 1};
        item_list list(std::from_range, values);

        EXPECT_EQ(list.unique(), 3u);
        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 1));
        EXPECT_EQ(
            list.unique([](const auto&, const auto&) { return true; }),
            2u
        );
        EXPECT_THAT(values_of(list), ElementsAre(1));
        EXPECT_EQ(item_list().unique(), 0u);
    }

    // ── Dispose Tests ───────────────────────────────────────────────────────
    TEST_F(dispose_tests, clear_and_dispose__default_delete) {
        const int live = item::live;
        item_list list = make_owned({1, 2, 3});
        EXPECT_EQ(item::live, live + 3);

        list.clear_and_dispose(std::default_delete<item>());

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(item::live, live);
    }

    TEST_F(dispose_tests, disposer_gets_unlinked_elements_in_order) {
        items values{1, 2, 1, 3};
        item_list list(std::from_range, values);
        std::vector<const item*> disposed;
        const auto disposer = [&](item* const element) {
            EXPECT_FALSE(element->linked());
            disposed.push_back(element);
        };

        EXPECT_EQ(list.remove_and_dispose(1, disposer), 2u);
        list.clear_and_dispose(disposer);

        EXPECT_THAT(
            disposed,
            ElementsAre(&values[0], &values[2], &values[1], &values[3])
        );
    }

    TEST_F(dispose_tests, erase_and_dispose) {
        const std::default_delete<item> disposer;
        const int live = item::live;
        item_list list = make_owned({1, 2, 3, 4, 5});

        list.pop_front_and_dispose(disposer);
        EXPECT_EQ(
            list.erase_after_and_dispose(list.begin(), disposer)->value,
            4
        );
        EXPECT_THAT(values_of(list), ElementsAre(2, 4, 5));

        list.erase_after_and_dispose(list.begin(), list.end(), disposer);
        EXPECT_THAT(values_of(list), ElementsAre(2));
        EXPECT_EQ(item::live, live + 1);

        list.clear_and_dispose(disposer);
        EXPECT_EQ(item::live, live);
    }

    TEST_F(dispose_tests, remove_and_dispose__value_may_be_an_element) {
        const std::default_delete<item> disposer;
        item_list list = make_owned({1, 1, 2, 1, 3, 3});

        EXPECT_EQ(list.remove_and_dispose(list.front(), disposer), 3u);
        EXPECT_EQ(list.unique_and_dispose(disposer), 1u);
        EXPECT_THAT(values_of(list), ElementsAre(2, 3));

        EXPECT_EQ(
            list.unique_and_dispose(
                [](const auto&, const auto&) { return true; },
                disposer
            ),
            1u
        );
        EXPECT_EQ(
            list.remove_and_dispose_if(
                [](const auto&) { return true; },
                disposer
            ),
            1u
        );
        EXPECT_TRUE(list.empty());
    }

    // ── Splice Tests ────────────────────────────────────────────────────────
    TEST_F(splice_tests, whole_list) {
        items a_values{1, 4};
        items b_values{2, 3};
        item_list a(std::from_range, a_values);
        item_list b(std::from_range, b_values);

        a.splice_after(a.begin(), b);
        EXPECT_THAT(values_of(a), ElementsAre(1, 2, 3, 4));
        EXPECT_TRUE(b.empty());

        // An empty list.
        a.splice_after(a.begin(), std::move(b));
        EXPECT_THAT(values_of(a), ElementsAre(1, 2, 3, 4));
    }

    TEST_F(splice_tests, one_element) {
        items a_values{1, 3};
        items b_values{9, 2};
        item_list a(std::from_range, a_values);
        item_list b(std::from_range, b_values);

        a.splice_after(a.begin(), b, b.begin());
        EXPECT_THAT(values_of(a), ElementsAre(1, 2, 3));
        EXPECT_THAT(values_of(b), ElementsAre(9));

        // Within one list, and where nothing changes.
        a.splice_after(a.before_begin(), a, a.iterator_to(b_values[1]));
        EXPECT_THAT(values_of(a), ElementsAre(3, 1, 2));
        a.splice_after(a.begin(), a, a.begin());
        a.splice_after(std::next(a.begin()), a, a.begin());
        EXPECT_THAT(values_of(a), ElementsAre(3, 1, 2));
    }

    TEST_F(splice_tests, range) {
        items a_values{1, 5};
        items b_values{9, 2, 3, 4, 8};
        item_list a(std::from_range, a_values);
        item_list b(std::from_range, b_values);

        a.splice_after(
            a.begin(),
            b,
            b.begin(),
            b.iterator_to(b_values[4])
        );
        EXPECT_THAT(values_of(a), ElementsAre(1, 2, 3, 4, 5));
        EXPECT_THAT(values_of(b), ElementsAre(9, 8));

        // `position` may be `last`, within one list.
        const auto last = a.iterator_to(b_values[3]);
        a.splice_after(last, a, a.begin(), last);
        EXPECT_THAT(values_of(a), ElementsAre(1, 4, 2, 3, 5));

        // Empty ranges.
        a.splice_after(a.begin(), b, b.begin(), std::next(b.begin()));
        a.splice_after(a.begin(), b, b.begin(), b.begin());
        EXPECT_THAT(values_of(a), ElementsAre(1, 4, 2, 3, 5));
    }

    // ── Ordering Tests ──────────────────────────────────────────────────────
    TEST_F(ordering_tests, merge__is_stable) {
        items a_values{{1, 0}, {3, 1}};
        items b_values{{0, 2}, {1, 3}, {3, 4}, {5, 5}};
        item_list a(std::from_range, a_values);
        item_list b(std::from_range, b_values);

        a.merge(b);
        EXPECT_THAT(ids_of(a), ElementsAre(2, 0, 3, 1, 4, 5));
        EXPECT_TRUE(b.empty());

        a.merge(a);
        EXPECT_THAT(ids_of(a), ElementsAre(2, 0, 3, 1, 4, 5));
    }

    TEST_F(ordering_tests, sort__is_stable_and_moves_no_objects) {
        items values{{3, 0}, {1, 1}, {3, 2}, {2, 3}, {1, 4}};
        item_list list(std::from_range, values);

        list.sort();
        EXPECT_THAT(ids_of(list), ElementsAre(1, 4, 3, 0, 2));
        EXPECT_EQ(&list.front(), &values[1]);

        list.sort(std::greater<>());
        EXPECT_THAT(ids_of(list), ElementsAre(0, 2, 3, 1, 4));
    }

    TEST_F(ordering_tests, reverse) {
        items values{1, 2, 3};
        item_list list(std::from_range, values);

        list.reverse();
        EXPECT_THAT(values_of(list), ElementsAre(3, 2, 1));
        EXPECT_EQ(linked_in(values), 3);

        item_list empty;
        empty.reverse();
        EXPECT_TRUE(empty.empty());
    }

    // ── Tag Tests ───────────────────────────────────────────────────────────
    TEST_F(tag_tests, one_object_in_two_lists) {
        items values{2, 1, 3};
        item_list list(std::from_range, values);
        intrusive_forward_list<item, other_tag> other_list(
            std::from_range,
            values
        );

        list.sort();
        other_list.pop_front();

        EXPECT_THAT(values_of(list), ElementsAre(1, 2, 3));
        EXPECT_THAT(values_of(other_list), ElementsAre(1, 3));
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, insert_range__leaves_list_unchanged) {
        items values{1, 2, 3, 4};
        item_list list;
        list.push_front(values[3]);

        const auto throwing = [](struct item& element) -> struct item& {
            if (element.value == 3) {
                throw std::runtime_error("throwing");
            }
            return element;
        };
        EXPECT_THROW(
            list.prepend_range(values | std::views::transform(throwing)),
            std::runtime_error
        );

        EXPECT_THAT(values_of(list), ElementsAre(4));
        EXPECT_EQ(linked_in(values), 1);
    }

    TEST_F(exception_tests, remove_if__disposes_of_those_found) {
        const int live = item::live;
        item_list list = make_owned({1, 2, 3, 4});

        EXPECT_THROW(
            list.remove_and_dispose_if(
                [](const struct item& element) -> bool {
                    if (element.value == 3) {
                        throw std::runtime_error("throwing");
                    }
                    return true;
                },
                std::default_delete<item>()
            ),
            std::runtime_error
        );

        EXPECT_THAT(values_of(list), ElementsAre(3, 4));
        EXPECT_EQ(item::live, live + 2);
        list.clear_and_dispose(std::default_delete<item>());
    }

    TEST_F(exception_tests, sort_and_merge__lose_no_elements) {
        items values{5, 3, 4, 1, 2, 0, 7, 6};
        for (int limit = 1; limit < 12; ++limit) {
            item_list list(std::from_range, values);
            int calls = 0;
            EXPECT_THROW(
                list.sort([&](const auto& lhs, const auto& rhs) {
                    if (++calls == limit) {
                        throw std::runtime_error("throwing");
                    }
                    return lhs < rhs;
                }),
                std::runtime_error
            );
            EXPECT_EQ(std::ranges::distance(list), 8);
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, works_in_constant_expressions) {
        static_assert([] {
            std::array<number, 5> values{3, 1, 2, 1, 5};
            intrusive_forward_list<number> list(std::from_range, values);
            list.sort();
            list.unique();
            list.reverse();
            list.pop_front();
            list.erase_after(list.iterator_to(values[2]));

            intrusive_forward_list<number> moved = std::move(list);
            const std::array<int, 2> expected{3, 2};
            return
                std::ranges::equal(moved, expected, {}, &number::value) &&
                !values[1].is_linked() &&
                values[2].is_linked();
        }());

        static_assert([] {
            intrusive_forward_list<number> list;
            list.push_front(*new number(1));
            list.push_front(*new number(2));
            list.clear_and_dispose(std::default_delete<number>());
            return list.empty();
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, swap_erase_and_erase_if) {
        items a_values{1, 2, 3};
        items b_values{2, 2};
        item_list a(std::from_range, a_values);
        item_list b(std::from_range, b_values);

        swap(a, b);
        EXPECT_THAT(values_of(b), ElementsAre(1, 2, 3));

        EXPECT_EQ(erase(a, 2), 2u);
        EXPECT_TRUE(a.empty());

        EXPECT_EQ(
            erase_if(b, [](const auto& x) { return x.value != 2; }),
            2u
        );
        EXPECT_THAT(values_of(b), ElementsAre(2));
    }

    // ── Random Tests ────────────────────────────────────────────────────────
    // Does the same to a `std::forward_list`, and compares.
    TEST_F(random_tests, matches_std_forward_list) {
        std::mt19937 random(12345);
        std::deque<item> storage;
        for (int i = 0; i < 64; ++i) {
            storage.emplace_back(0, i);
        }
        item_list list;
        std::forward_list<int> expected;

        for (int step = 0; step < 20'000; ++step) {
            struct item& element = storage[random() % storage.size()];
            const auto length = std::ranges::distance(expected);
            const auto offset = static_cast<std::ptrdiff_t>(
                random() % static_cast<std::size_t>(length + 1)
            );
            const auto at = std::next(list.before_begin(), offset);
            const auto expected_at = std::next(
                expected.before_begin(),
                offset
            );

            switch (random() % 16) {
            case 0:
                list.sort();
                expected.sort();
                break;
            case 1:
                list.reverse();
                expected.reverse();
                break;
            case 2:
                ASSERT_EQ(list.unique(), expected.unique());
                break;
            case 3:
                ASSERT_EQ(list.remove(7), expected.remove(7));
                break;
            case 4: {
                // Move the end of the list to the front.
                item_list tail;
                tail.splice_after(
                    tail.before_begin(),
                    list,
                    at,
                    list.end()
                );
                list.splice_after(list.before_begin(), tail);

                std::forward_list<int> expected_tail;
                expected_tail.splice_after(
                    expected_tail.before_begin(),
                    expected,
                    expected_at,
                    expected.end()
                );
                expected.splice_after(
                    expected.before_begin(),
                    expected_tail
                );
                break;
            }
            case 5:
            case 6:
                if (offset != length) {
                    list.erase_after(at);
                    expected.erase_after(expected_at);
                }
                break;
            default:
                if (!element.linked()) {
                    element.value = static_cast<int>(random() % 10);
                    list.insert_after(at, element);
                    expected.insert_after(expected_at, element.value);
                }
            }

            ASSERT_TRUE(
                std::ranges::equal(list, expected, {}, &item::value)
            );
            ASSERT_EQ(
                std::ranges::count_if(storage, &item::linked),
                std::ranges::distance(expected)
            );
        }
    }
} // namespace containers::intrusive_forward_list_testing
