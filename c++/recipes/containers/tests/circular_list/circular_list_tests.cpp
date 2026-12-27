// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <memory_resource>
#include <random>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include "containers/circular_list.hpp"

namespace containers::circular_list_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::circular_list;
    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class layout_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class circular_tests : public ::testing::Test {};

        class splice_tests : public ::testing::Test {};

        class ordering_tests : public ::testing::Test {};

        class allocator_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── `struct allocation_stats` Definition ────────────────────────────
        struct allocation_stats {
            // ── Fields ──────────────────────────────────────────────────────
            int allocations = 0;

            int deallocations = 0;

            // Elements allocated and not yet freed.
            std::ptrdiff_t live = 0;
        };

        // ── `struct test_allocator` Definition ──────────────────────────────
        // Counts what it allocates. Two allocators are equal only when they
        // have the same id, so tests can tell them apart. `Propagate` says
        // whether it follows its container on copy, move and swap.
        template<typename T, bool Propagate>
        struct test_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            using propagate_on_container_copy_assignment =
                std::bool_constant<Propagate>;

            using propagate_on_container_move_assignment =
                std::bool_constant<Propagate>;

            using propagate_on_container_swap = std::bool_constant<Propagate>;

            using is_always_equal = std::false_type;

            template<typename U>
            struct rebind {
                using other = struct test_allocator<U, Propagate>;
            };

            // ── Fields ──────────────────────────────────────────────────────
            struct allocation_stats* stats;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            test_allocator(
                struct allocation_stats* const stats,
                const int id
            ) noexcept : stats(stats), id(id) {}

            template<typename U>
            test_allocator(
                const struct test_allocator<U, Propagate>& other
            ) noexcept : stats(other.stats), id(other.id) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const struct test_allocator& lhs,
                const struct test_allocator& rhs
            ) noexcept -> bool {
                return lhs.id == rhs.id;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> T* {
                ++this->stats->allocations;
                this->stats->live += static_cast<std::ptrdiff_t>(n);
                return std::allocator<T>().allocate(n);
            }

            void deallocate(T* const ptr, const std::size_t n) noexcept {
                ++this->stats->deallocations;
                this->stats->live -= static_cast<std::ptrdiff_t>(n);
                std::allocator<T>().deallocate(ptr, n);
            }

            // A copied list gets an allocator with an id 100 higher, so
            // tests can see this was called.
            [[nodiscard]]
            auto select_on_container_copy_construction() const
                -> struct test_allocator {
                return test_allocator(this->stats, this->id + 100);
            }
        };

        // ── `struct throwing` Definition ────────────────────────────────────
        // Copies, moves and assignments count down `countdown`, and the one
        // that reaches 0 throws. `live` counts objects not yet
        // destroyed.
        struct throwing {
            // ── Fields ──────────────────────────────────────────────────────
            static inline int live = 0;

            // -1 never throws.
            static inline int countdown = -1;

            int value;

            // ── Static Methods ──────────────────────────────────────────────
            static void tick() {
                if (countdown > 0 && --countdown == 0) {
                    throw std::runtime_error("throwing");
                }
            }

            // ── Constructors ────────────────────────────────────────────────
            throwing(const int value) : value(value) { ++live; }

            throwing(const struct throwing& other) : value(other.value) {
                tick();
                ++live;
            }

            throwing(struct throwing&& other) noexcept(false)
                : value(other.value) {
                tick();
                ++live;
            }

            // ── Destructor ──────────────────────────────────────────────────
            ~throwing() { --live; }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct throwing& other
            ) -> struct throwing& {
                tick();
                this->value = other.value;
                return *this;
            }

            auto operator=(struct throwing&& other) -> struct throwing& {
                tick();
                this->value = other.value;
                return *this;
            }

            [[nodiscard]]
            friend auto operator==(
                const struct throwing& lhs,
                const struct throwing& rhs
            ) noexcept -> bool {
                return lhs.value == rhs.value;
            }
        };

        // ── `struct less_only` Definition ───────────────────────────────────
        // Has `<` but not `<=>`, so it is ordered with `<`.
        struct less_only {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<(
                const struct less_only& lhs,
                const struct less_only& rhs
            ) noexcept -> bool {
                return lhs.value < rhs.value;
            }
        };

        // ── `struct unordered` Definition ───────────────────────────────────
        struct unordered {
            // ── Fields ──────────────────────────────────────────────────────
            int value;
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a list of itself while still incomplete, as
        // `std::list` allows.
        struct tree {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            circular_list<struct tree> children;
        };

        // ── `struct keyed` Definition ───────────────────────────────────────
        // Ordered by `key` alone, so tests can see whether equal elements
        // keep their order.
        struct keyed {
            // ── Fields ──────────────────────────────────────────────────────
            int key;

            int id;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const struct keyed&,
                const struct keyed&
            ) noexcept -> bool = default;

            [[nodiscard]]
            friend auto operator<(
                const struct keyed& lhs,
                const struct keyed& rhs
            ) noexcept -> bool {
                return lhs.key < rhs.key;
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_list = circular_list<int>;

        using string_list = circular_list<std::string>;

        using move_only_list = circular_list<std::unique_ptr<int>>;

        using propagating = struct test_allocator<int, true>;

        using fixed = struct test_allocator<int, false>;

        using fixed_string = struct test_allocator<std::string, false>;

        // ── Functions ───────────────────────────────────────────────────────
        // A single-pass range of `values`, so code paths for input-only
        // iterators get tested.
        [[nodiscard]]
        auto input_of(const std::string& values) -> std::istringstream {
            return std::istringstream(values);
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<int_list::value_type, int>);
        static_assert(
            std::is_same_v<int_list::allocator_type, std::allocator<int>>
        );
        static_assert(std::is_same_v<int_list::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_list::difference_type, std::ptrdiff_t>
        );
        static_assert(std::is_same_v<int_list::reference, int&>);
        static_assert(std::is_same_v<int_list::const_reference, const int&>);
        static_assert(std::is_same_v<int_list::pointer, int*>);
        static_assert(std::is_same_v<int_list::const_pointer, const int*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, iterators_are_bidirectional) {
        static_assert(std::bidirectional_iterator<int_list::iterator>);
        static_assert(std::bidirectional_iterator<int_list::const_iterator>);
        static_assert(!std::random_access_iterator<int_list::iterator>);
        static_assert(std::ranges::bidirectional_range<const int_list>);
        static_assert(std::ranges::sized_range<const int_list>);
        static_assert(
            std::is_same_v<
                int_list::reverse_iterator,
                std::reverse_iterator<int_list::iterator>
            >
        );
        static_assert(
            std::is_same_v<
                int_list::const_reverse_iterator,
                std::reverse_iterator<int_list::const_iterator>
            >
        );
        static_assert(
            std::is_convertible_v<
                int_list::iterator,
                int_list::const_iterator
            >
        );
        static_assert(
            !std::is_convertible_v<
                int_list::const_iterator,
                int_list::iterator
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pmr_alias) {
        static_assert(
            std::is_same_v<
                containers::pmr::circular_list<int>,
                circular_list<int, std::pmr::polymorphic_allocator<int>>
            >
        );

        SUCCEED();
    }

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, iterator_is_one_pointer) {
        static_assert(sizeof(int_list::iterator) == sizeof(void*));
        static_assert(sizeof(int_list::const_iterator) == sizeof(void*));

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_list list;

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(list.begin(), list.end());
        static_assert(std::is_nothrow_default_constructible_v<int_list>);
    }

    TEST_F(constructor_tests, allocator_constructor__keeps_allocator) {
        struct allocation_stats stats;
        const circular_list<int, fixed> list(fixed(&stats, 7));

        EXPECT_EQ(list.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 0);
    }

    TEST_F(constructor_tests, count_constructor__value_initializes) {
        const int_list list(4);

        EXPECT_THAT(list, ElementsAre(0, 0, 0, 0));
        EXPECT_THAT(int_list(0), ElementsAre());
        static_assert(!std::is_convertible_v<std::size_t, int_list>);
    }

    TEST_F(constructor_tests, count_constructor__needs_no_copies) {
        const move_only_list list(2);

        EXPECT_EQ(list.size(), 2u);
        EXPECT_EQ(list.front(), nullptr);
    }

    TEST_F(constructor_tests, count_value_constructor__copies_value) {
        const string_list list(3, "x");

        EXPECT_THAT(list, ElementsAre("x", "x", "x"));

        // Two ints are a count and a value, not an iterator pair.
        EXPECT_THAT(int_list(2, 7), ElementsAre(7, 7));
    }

    TEST_F(constructor_tests, iterator_constructor__forward_and_input) {
        const std::list<int> values{1, 2, 3};
        const int_list from_forward(values.begin(), values.end());

        auto input = input_of("4 5 6");
        const int_list from_input{
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        };

        EXPECT_THAT(from_forward, ElementsAre(1, 2, 3));
        EXPECT_THAT(from_input, ElementsAre(4, 5, 6));
    }

    TEST_F(constructor_tests, initializer_list_constructor) {
        const int_list list{3, 1, 2};

        EXPECT_THAT(list, ElementsAre(3, 1, 2));
        EXPECT_THAT(int_list{5}, ElementsAre(5));
    }

    TEST_F(constructor_tests, from_range_constructor) {
        const int_list from_list(std::from_range, std::list<int>{1, 2});
        const int_list from_view(
            std::from_range,
            std::views::iota(0, 4) | std::views::filter([](int x) {
                return x % 2 == 0;
            })
        );
        auto input = input_of("7 8");
        const int_list from_input(
            std::from_range,
            std::views::istream<int>(input)
        );

        EXPECT_THAT(from_list, ElementsAre(1, 2));
        EXPECT_THAT(from_view, ElementsAre(0, 2));
        EXPECT_THAT(from_input, ElementsAre(7, 8));
    }

    TEST_F(constructor_tests, copy_constructor__copies) {
        const string_list src_list{"a", "b"};

        string_list dst_list = src_list;
        dst_list.front() = "z";

        EXPECT_THAT(src_list, ElementsAre("a", "b"));
        EXPECT_THAT(dst_list, ElementsAre("z", "b"));
    }

    TEST_F(constructor_tests, copy_constructor__selects_allocator) {
        struct allocation_stats stats;
        const circular_list<int, fixed> src_list({1, 2}, fixed(&stats, 1));

        const circular_list<int, fixed> selected = src_list;
        const circular_list<int, fixed> given(src_list, fixed(&stats, 2));

        EXPECT_EQ(selected.get_allocator().id, 101);
        EXPECT_EQ(given.get_allocator().id, 2);
        EXPECT_THAT(given, ElementsAre(1, 2));
    }

    TEST_F(constructor_tests, move_constructor__steals_nodes) {
        int_list src_list{1, 2, 3};
        const auto it = src_list.begin();

        const int_list dst_list = std::move(src_list);

        // Iterators follow their elements into the new list.
        EXPECT_EQ(dst_list.begin(), it);
        EXPECT_THAT(dst_list, ElementsAre(1, 2, 3));
        EXPECT_EQ(dst_list.size(), 3u);
        EXPECT_EQ(dst_list.back(), 3);
        EXPECT_TRUE(src_list.empty());

        // A moved-from list can be used again.
        src_list.push_back(4);

        EXPECT_THAT(src_list, ElementsAre(4));
        static_assert(std::is_nothrow_move_constructible_v<int_list>);
    }

    TEST_F(constructor_tests, move_constructor__equal_allocator_steals) {
        struct allocation_stats stats;
        circular_list<int, fixed> src_list({1, 2}, fixed(&stats, 1));
        const auto it = src_list.begin();

        const circular_list<int, fixed> dst_list(
            std::move(src_list),
            fixed(&stats, 1)
        );

        EXPECT_EQ(dst_list.begin(), it);
        EXPECT_TRUE(src_list.empty());
    }

    TEST_F(constructor_tests, move_constructor__unequal_allocator_moves) {
        struct allocation_stats stats;
        circular_list<std::string, fixed_string> src_list(
            {"a", "b"},
            fixed_string(&stats, 1)
        );
        const std::string* const first = &src_list.front();

        const circular_list<std::string, fixed_string> dst_list(
            std::move(src_list),
            fixed_string(&stats, 2)
        );

        EXPECT_THAT(dst_list, ElementsAre("a", "b"));
        EXPECT_NE(&dst_list.front(), first);
        EXPECT_EQ(dst_list.get_allocator().id, 2);
    }

    TEST_F(constructor_tests, deduction_guides) {
        const std::list<double> values{1.0, 2.0};
        const circular_list from_iterators(values.begin(), values.end());
        const circular_list from_range(std::from_range, values);
        const circular_list from_list{1, 2, 3};

        static_assert(
            std::is_same_v<
                decltype(from_iterators),
                const circular_list<double>
            >
        );
        static_assert(
            std::is_same_v<decltype(from_range), const circular_list<double>>
        );
        static_assert(
            std::is_same_v<decltype(from_list), const circular_list<int>>
        );
        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto value = std::make_shared<int>(42);

        {
            const containers::circular_list<std::shared_ptr<int>> list(
                3,
                value
            );

            EXPECT_EQ(value.use_count(), 4);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    TEST_F(destructor_tests, long_list__does_not_recurse) {
        const int_list list(1'000'000);

        EXPECT_EQ(list.size(), 1'000'000u);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__reuses_nodes) {
        const string_list longer{"a", "b", "c"};
        const string_list shorter{"d"};
        string_list list{"x", "y"};
        const auto it = list.begin();

        list = longer;

        EXPECT_EQ(list, longer);
        EXPECT_EQ(list.begin(), it);

        list = shorter;

        EXPECT_EQ(list, shorter);
        EXPECT_EQ(list.begin(), it);
    }

    TEST_F(operator_tests, assignment__self) {
        string_list list{"a", "b"};
        string_list& circular_list_ref = list;

        list = std::as_const(circular_list_ref);

        EXPECT_THAT(list, ElementsAre("a", "b"));

        list = std::move(circular_list_ref);

        EXPECT_THAT(list, ElementsAre("a", "b"));
    }

    TEST_F(operator_tests, move_assignment__steals_nodes) {
        move_only_list src_list;
        src_list.push_front(std::make_unique<int>(1));
        const auto it = src_list.begin();
        move_only_list dst_list(3);

        dst_list = std::move(src_list);

        EXPECT_EQ(dst_list.begin(), it);
        EXPECT_EQ(std::next(it), dst_list.end());
        EXPECT_TRUE(src_list.empty());
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<int_list>);
        static_assert(
            std::is_nothrow_move_assignable_v<circular_list<int, propagating>>
        );
        static_assert(
            !std::is_nothrow_move_assignable_v<circular_list<int, fixed>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_list list{9};

        list = {1, 2, 3};

        EXPECT_THAT(list, ElementsAre(1, 2, 3));
    }

    TEST_F(operator_tests, equality) {
        EXPECT_EQ((int_list{1, 2}), (int_list{1, 2}));
        EXPECT_NE((int_list{1, 2}), (int_list{1, 2, 3}));
        EXPECT_NE((int_list{1, 2}), (int_list{1, 3}));
        EXPECT_EQ(int_list(), int_list());
        static_assert(
            !std::equality_comparable<circular_list<struct unordered>>
        );
    }

    TEST_F(operator_tests, three_way__strong_ordering) {
        static_assert(
            std::is_same_v<
                decltype(int_list() <=> int_list()),
                std::strong_ordering
            >
        );

        EXPECT_TRUE((int_list{1, 2} <=> int_list{1, 3}) < 0);
        EXPECT_TRUE((int_list{1, 2} <=> int_list{1, 2, 0}) < 0);
        EXPECT_TRUE((int_list{2} <=> int_list{1, 9}) > 0);
        EXPECT_TRUE((int_list{1} < int_list{1, 0}));
    }

    TEST_F(operator_tests, three_way__weak_and_partial_ordering) {
        const circular_list<struct less_only> lhs{{1}, {2}};
        const circular_list<struct less_only> rhs{{1}, {3}};
        const double nan = std::numeric_limits<double>::quiet_NaN();

        EXPECT_EQ(lhs <=> rhs, std::weak_ordering::less);
        EXPECT_EQ(lhs <=> lhs, std::weak_ordering::equivalent);
        EXPECT_EQ(
            (circular_list<double>{nan} <=> circular_list<double>{1.0}),
            std::partial_ordering::unordered
        );
        static_assert(
            !std::three_way_comparable<circular_list<struct unordered>>
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, assign_count__grows_and_shrinks) {
        int_list list{1, 2};

        list.assign(5, 7);

        EXPECT_THAT(list, ElementsAre(7, 7, 7, 7, 7));

        list.assign(2, 3);

        EXPECT_THAT(list, ElementsAre(3, 3));

        list.assign(0, 3);

        EXPECT_THAT(list, ElementsAre());
    }

    TEST_F(method_tests, assign_count__own_element) {
        string_list list{"a", "b", "c"};

        list.assign(5, *std::next(list.begin()));

        EXPECT_THAT(list, ElementsAre("b", "b", "b", "b", "b"));

        list.assign(1, *std::next(list.begin(), 4));

        EXPECT_THAT(list, ElementsAre("b"));
    }

    TEST_F(method_tests, assign_iterators__forward_and_input) {
        int_list list{9, 9, 9, 9};
        const std::list<int> values{1, 2};

        list.assign(values.begin(), values.end());

        EXPECT_THAT(list, ElementsAre(1, 2));

        auto input = input_of("4 5 6 7 8");
        list.assign(
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(list, ElementsAre(4, 5, 6, 7, 8));
    }

    TEST_F(method_tests, assign_initializer_list_and_range) {
        int_list list;

        list.assign({3, 2, 1});

        EXPECT_THAT(list, ElementsAre(3, 2, 1));

        list.assign_range(std::views::iota(5, 7));

        EXPECT_THAT(list, ElementsAre(5, 6));
    }

    TEST_F(method_tests, iterators__walk_both_ways) {
        int_list list{1, 2, 3};
        const int_list& const_list = list;

        EXPECT_THAT(
            std::vector<int>(list.rbegin(), list.rend()),
            ElementsAre(3, 2, 1)
        );
        EXPECT_THAT(
            std::vector<int>(const_list.rbegin(), const_list.rend()),
            ElementsAre(3, 2, 1)
        );
        EXPECT_EQ(list.begin(), list.cbegin());
        EXPECT_EQ(list.end(), list.cend());
        EXPECT_EQ(const_list.rbegin(), list.crbegin());
        EXPECT_EQ(const_list.rend(), list.crend());
        EXPECT_EQ(*std::prev(list.end()), 3);

        const int_list empty;

        EXPECT_EQ(empty.begin(), empty.end());
        EXPECT_EQ(empty.rbegin(), empty.rend());
    }

    TEST_F(method_tests, iterators__know_the_end) {
        int_list list{1};
        auto it = list.begin();

        EXPECT_EQ(it.next(), 1);
        EXPECT_EQ(it, list.end());
        EXPECT_FALSE(it.has_value());
        EXPECT_FALSE(list.cend().try_value().has_value());
        EXPECT_THROW(static_cast<void>(it.value()), std::runtime_error);
        EXPECT_FALSE(int_list().begin().has_value());
    }

    TEST_F(method_tests, size__counts_elements) {
        int_list list;

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(list.size(), 0u);

        list.push_back(1);
        list.push_front(0);

        EXPECT_FALSE(list.empty());
        EXPECT_EQ(list.size(), 2u);
    }

    TEST_F(method_tests, max_size__fits_iterator_differences) {
        EXPECT_GT(int_list().max_size(), 1u << 20);
        EXPECT_LE(
            int_list().max_size(),
            static_cast<std::size_t>(
                std::numeric_limits<std::ptrdiff_t>::max()
            )
        );
    }

    TEST_F(method_tests, front__is_first_element) {
        int_list list{1, 2};

        list.front() = 5;

        EXPECT_EQ(std::as_const(list).front(), 5);
        EXPECT_THAT(list, ElementsAre(5, 2));
    }

    TEST_F(method_tests, back__is_last_element) {
        int_list list{1, 2};

        list.back() = 5;

        EXPECT_EQ(std::as_const(list).back(), 5);
        EXPECT_THAT(list, ElementsAre(1, 5));
    }

    TEST_F(method_tests, emplace_front__returns_new_element) {
        string_list list{"b"};

        std::string& added = list.emplace_front(3, 'z');

        EXPECT_EQ(&added, &list.front());
        EXPECT_THAT(list, ElementsAre("zzz", "b"));
    }

    TEST_F(method_tests, push_front__copies_moves_and_own_element) {
        string_list list{"b"};
        const std::string text = "a";

        list.push_front(text);
        list.push_front(*std::next(list.begin()));

        EXPECT_THAT(list, ElementsAre("b", "a", "b"));

        move_only_list moved;
        auto value = std::make_unique<int>(1);
        moved.push_front(std::move(value));

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(*moved.front(), 1);
    }

    TEST_F(method_tests, prepend_range__keeps_order) {
        int_list list{4};

        list.prepend_range(std::views::iota(1, 4));
        list.prepend_range(std::list<int>());

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 4));
    }

    TEST_F(method_tests, pop_front__removes_first) {
        const auto value = std::make_shared<int>(1);
        containers::circular_list<std::shared_ptr<int>> list{value, value};

        list.pop_front();

        EXPECT_EQ(value.use_count(), 2);

        list.pop_front();

        EXPECT_TRUE(list.empty());
    }

    TEST_F(method_tests, emplace_back__returns_new_element) {
        string_list list{"b"};

        std::string& added = list.emplace_back(3, 'z');

        EXPECT_EQ(&added, &list.back());
        EXPECT_THAT(list, ElementsAre("b", "zzz"));
    }

    TEST_F(method_tests, push_back__copies_moves_and_own_element) {
        string_list list{"b"};
        const std::string text = "a";

        list.push_back(text);
        list.push_back(list.front());

        EXPECT_THAT(list, ElementsAre("b", "a", "b"));

        move_only_list moved;
        auto value = std::make_unique<int>(1);
        moved.push_back(std::move(value));

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(*moved.back(), 1);
    }

    TEST_F(method_tests, append_range__keeps_order) {
        int_list list{0};

        list.append_range(std::views::iota(1, 4));
        list.append_range(std::vector<int>());
        list.append_range(list);

        EXPECT_THAT(list, ElementsAre(0, 1, 2, 3, 0, 1, 2, 3));
    }

    TEST_F(method_tests, pop_back__removes_last) {
        int_list list{1, 2};

        list.pop_back();

        EXPECT_THAT(list, ElementsAre(1));

        list.pop_back();

        EXPECT_TRUE(list.empty());
        EXPECT_EQ(list.begin(), list.end());
    }

    TEST_F(method_tests, emplace__constructs_in_place) {
        containers::circular_list<std::pair<int, std::string>> list;

        const auto last = list.emplace(list.end(), 2, "b");
        const auto first = list.emplace(last, 1, "a");

        EXPECT_EQ(first->second, "a");
        EXPECT_EQ(last->second, "b");
        EXPECT_EQ(list.begin(), first);
        EXPECT_EQ(std::next(first), last);
        EXPECT_EQ(std::next(last), list.end());
    }

    TEST_F(method_tests, insert__one) {
        int_list list{1, 3};

        const auto it = list.insert(std::next(list.begin()), 2);

        EXPECT_EQ(*it, 2);
        EXPECT_THAT(list, ElementsAre(1, 2, 3));

        list.insert(list.begin(), list.back());

        EXPECT_THAT(list, ElementsAre(3, 1, 2, 3));
    }

    TEST_F(method_tests, insert__count) {
        string_list list{"a", "b"};

        const auto it = list.insert(list.end(), 2, list.front());

        EXPECT_THAT(list, ElementsAre("a", "b", "a", "a"));
        EXPECT_EQ(std::next(it, 2), list.end());

        // Inserting nothing returns the position itself.
        EXPECT_EQ(list.insert(list.begin(), 0, "z"), list.begin());
        EXPECT_EQ(list.size(), 4u);
    }

    TEST_F(method_tests, insert__iterators) {
        int_list list{1, 5};
        const std::vector<int> values{2, 3};
        const auto last = std::prev(list.end());

        const auto it = list.insert(last, values.begin(), values.end());

        EXPECT_EQ(*it, 2);

        auto input = input_of("4");
        list.insert(
            last,
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 4, 5));
        EXPECT_EQ(list.insert(last, values.end(), values.end()), last);
    }

    TEST_F(method_tests, insert__initializer_list_and_range) {
        int_list list{1, 6};
        const auto last = std::prev(list.end());

        const auto first = list.insert(last, {2, 3});
        const auto second = list.insert_range(last, std::views::iota(4, 6));

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 4, 5, 6));
        EXPECT_EQ(*first, 2);
        EXPECT_EQ(*second, 4);
        EXPECT_EQ(list.insert_range(last, std::vector<int>()), last);
    }

    TEST_F(method_tests, erase__one) {
        int_list list{1, 2, 3};

        const auto it = list.erase(std::next(list.begin()));

        EXPECT_EQ(*it, 3);
        EXPECT_THAT(list, ElementsAre(1, 3));
        EXPECT_EQ(list.erase(it), list.end());
        EXPECT_EQ(list.erase(list.begin()), list.end());
        EXPECT_TRUE(list.empty());
    }

    TEST_F(method_tests, erase__range) {
        int_list list{1, 2, 3, 4};
        const auto last = std::prev(list.end());

        EXPECT_EQ(list.erase(std::next(list.begin()), last), last);
        EXPECT_THAT(list, ElementsAre(1, 4));
        EXPECT_EQ(list.erase(last, last), last);
        EXPECT_EQ(list.size(), 2u);
        EXPECT_EQ(list.erase(list.begin(), list.end()), list.end());
        EXPECT_TRUE(list.empty());
    }

    TEST_F(method_tests, resize__grows_and_shrinks) {
        int_list list{1, 2};

        list.resize(4);

        EXPECT_THAT(list, ElementsAre(1, 2, 0, 0));

        list.resize(5, 9);

        EXPECT_THAT(list, ElementsAre(1, 2, 0, 0, 9));

        list.resize(1);

        EXPECT_THAT(list, ElementsAre(1));

        list.resize(1);
        list.resize(3, list.front());

        EXPECT_THAT(list, ElementsAre(1, 1, 1));

        list.resize(0);

        EXPECT_THAT(list, ElementsAre());
    }

    TEST_F(method_tests, clear__empties) {
        int_list list{1, 2, 3};

        list.clear();

        EXPECT_TRUE(list.empty());

        list.push_back(1);

        EXPECT_THAT(list, ElementsAre(1));
    }

    TEST_F(method_tests, swap__exchanges_nodes) {
        int_list lhs{1, 2};
        int_list rhs{3};
        const auto it = lhs.begin();

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(3));
        EXPECT_THAT(rhs, ElementsAre(1, 2));
        EXPECT_EQ(rhs.begin(), it);
        EXPECT_EQ(lhs.size(), 1u);
        EXPECT_EQ(rhs.size(), 2u);

        // Each list's last element is linked to its new end.
        EXPECT_EQ(std::next(lhs.begin()), lhs.end());
        EXPECT_EQ(std::next(it, 2), rhs.end());

        int_list empty;
        lhs.swap(empty);

        EXPECT_TRUE(lhs.empty());
        EXPECT_EQ(lhs.begin(), lhs.end());
        EXPECT_THAT(empty, ElementsAre(3));
        static_assert(std::is_nothrow_swappable_v<int_list>);
    }

    TEST_F(method_tests, remove__returns_count) {
        int_list list{1, 2, 1, 1, 3, 1};

        EXPECT_EQ(list.remove(1), 4u);
        EXPECT_THAT(list, ElementsAre(2, 3));
        EXPECT_EQ(list.remove(7), 0u);
    }

    TEST_F(method_tests, remove__own_element) {
        string_list list{"a", "b", "a", "a"};

        // The argument is itself removed, but must last until the end.
        EXPECT_EQ(list.remove(list.front()), 3u);
        EXPECT_THAT(list, ElementsAre("b"));
    }

    TEST_F(method_tests, remove_if__keeps_order) {
        int_list list{1, 2, 3, 4, 5, 6};

        EXPECT_EQ(list.remove_if([](int x) { return x % 2 == 0; }), 3u);
        EXPECT_THAT(list, ElementsAre(1, 3, 5));
    }

    TEST_F(method_tests, unique__keeps_first_of_each_run) {
        containers::circular_list<struct keyed> list{
            {1, 0},
            {1, 1},
            {2, 2},
            {1, 3}
        };

        const auto removed = list.unique(
            [](const struct keyed& lhs, const struct keyed& rhs) {
                return lhs.key == rhs.key;
            }
        );

        EXPECT_EQ(removed, 1u);
        EXPECT_THAT(
            list,
            ElementsAre(keyed{1, 0}, keyed{2, 2}, keyed{1, 3})
        );

        int_list ints{1, 1, 1, 2, 2};

        EXPECT_EQ(ints.unique(), 3u);
        EXPECT_THAT(ints, ElementsAre(1, 2));
        EXPECT_EQ(int_list().unique(), 0u);
    }

    TEST_F(method_tests, unique__passes_later_element_first) {
        int_list list{1, 2, 3, 5};

        // Compares `*i` with the last element kept, in that order.
        EXPECT_EQ(
            list.unique([](int later, int kept) { return later - kept == 1; }),
            1u
        );
        EXPECT_THAT(list, ElementsAre(1, 3, 5));
    }

    TEST_F(method_tests, reverse) {
        int_list list{1, 2, 3};
        const auto it = list.begin();

        list.reverse();

        EXPECT_THAT(list, ElementsAre(3, 2, 1));
        EXPECT_EQ(std::next(list.begin(), 2), it);
        EXPECT_THAT(
            std::vector<int>(list.rbegin(), list.rend()),
            ElementsAre(1, 2, 3)
        );

        int_list empty;
        empty.reverse();

        EXPECT_TRUE(empty.empty());
    }

    // ── Circular Tests ──────────────────────────────────────────────────────
    TEST_F(circular_tests, end__goes_around_to_begin) {
        int_list list{1, 2};
        const int_list& const_list = list;

        EXPECT_EQ(std::next(list.end()), list.begin());
        EXPECT_EQ(std::next(const_list.end()), const_list.begin());
        EXPECT_EQ(std::next(list.begin(), 4), std::next(list.begin()));

        const int_list empty;

        EXPECT_EQ(std::next(empty.end()), empty.end());
    }

    TEST_F(circular_tests, begin__goes_back_around_to_end) {
        int_list list{1, 2};
        const int_list& const_list = list;

        EXPECT_EQ(std::prev(list.begin()), list.end());
        EXPECT_EQ(std::prev(const_list.begin()), const_list.end());
        EXPECT_EQ(std::prev(list.end(), 4), std::prev(list.end()));

        const int_list empty;

        EXPECT_EQ(std::prev(empty.begin()), empty.end());
    }

    TEST_F(circular_tests, try_next__marks_each_lap) {
        const int_list list{1, 2};
        std::vector<int> seen;

        auto it = list.begin();
        for (int i = 0; i < 7; ++i) {
            const auto value = it.try_next();
            seen.push_back(value.has_value() ? value->get() : -1);
        }

        EXPECT_THAT(seen, ElementsAre(1, 2, -1, 1, 2, -1, 1));
    }

    TEST_F(circular_tests, rotate_left__moves_first_to_last) {
        int_list list{1, 2, 3, 4};
        const auto it = list.begin();

        list.rotate_left();

        EXPECT_THAT(list, ElementsAre(2, 3, 4, 1));
        EXPECT_EQ(list.back(), 1);
        EXPECT_EQ(std::next(list.begin(), 3), it);

        list.rotate_left(2);

        EXPECT_THAT(list, ElementsAre(4, 1, 2, 3));
    }

    TEST_F(circular_tests, rotate_right__moves_last_to_first) {
        int_list list{1, 2, 3, 4};

        list.rotate_right();

        EXPECT_THAT(list, ElementsAre(4, 1, 2, 3));

        list.rotate_right(2);

        EXPECT_THAT(list, ElementsAre(2, 3, 4, 1));
        EXPECT_EQ(list.back(), 1);
    }

    TEST_F(circular_tests, rotate__matches_std_rotate) {
        for (std::size_t size = 0; size < 6; ++size) {
            for (std::size_t k = 0; k < 20; ++k) {
                std::vector<int> expected(size);
                std::ranges::copy(
                    std::views::iota(0, static_cast<int>(size)),
                    expected.begin()
                );
                int_list left(std::from_range, expected);
                int_list back = left;
                if (size != 0) {
                    std::ranges::rotate(
                        expected,
                        expected.begin() +
                            static_cast<std::ptrdiff_t>(k % size)
                    );
                }

                left.rotate_left(k);

                EXPECT_THAT(left, ::testing::ElementsAreArray(expected));

                left.rotate_right(k);

                EXPECT_EQ(left, back);

                // Adding at the end shows whether the last node is right.
                left.push_back(99);
                back.push_back(99);

                EXPECT_EQ(left, back);
            }
        }
    }

    TEST_F(circular_tests, rotate__huge_count) {
        int_list list{1, 2, 3};
        const std::size_t most = std::numeric_limits<std::size_t>::max();

        list.rotate_left(most - most % 3 - 2);

        EXPECT_THAT(list, ElementsAre(2, 3, 1));
    }

    // Every operation must leave the nodes linked into one ring, the same in
    // both directions, with the right size.
    TEST_F(circular_tests, every_operation__keeps_ring_closed) {
        const auto expect_closed = [](const int_list& list) {
            auto it = list.end();
            for (std::size_t i = 0; i <= list.size(); ++i) {
                const auto previous = it++;

                EXPECT_EQ(std::prev(it), previous);
                EXPECT_EQ(it == list.end(), i == list.size());
            }

            EXPECT_EQ(std::next(list.end()), list.begin());
            EXPECT_EQ(std::prev(list.begin()), list.end());
        };
        const auto check = [&](auto&& change) {
            int_list list{3, 1, 1, 2};
            int_list other{5, 6};
            change(list, other);
            expect_closed(list);
            expect_closed(other);
        };

        check([](auto& list, auto&) { list.clear(); });
        check([](auto& list, auto&) { list.resize(2); });
        check([](auto& list, auto&) { list.resize(7); });
        check([](auto& list, auto&) { list.assign(2, 9); });
        check([](auto& list, auto&) { list.assign(6, 9); });
        check([](auto& list, auto&) { list.push_front(9); });
        check([](auto& list, auto&) { list.push_back(9); });
        check([](auto& list, auto&) { list.pop_front(); });
        check([](auto& list, auto&) { list.pop_back(); });
        check([](auto& list, auto&) { list.sort(); });
        check([](auto& list, auto&) { list.sort(std::greater<>()); });
        check([](auto& list, auto&) { list.reverse(); });
        check([](auto& list, auto&) { list.unique(); });
        check([](auto& list, auto&) { list.remove(2); });
        check([](auto& list, auto&) {
            list.remove_if([](int) { return true; });
        });
        check([](auto& list, auto& other) { list.swap(other); });
        check([](auto& list, auto& other) { list.merge(other); });
        check([](auto& list, auto& other) { other.merge(list); });
        check([](auto& list, auto& other) { list = other; });
        check([](auto& list, auto& other) { list = std::move(other); });
        check([](auto& list, auto& other) {
            other.clear();
            list.swap(other);
        });
        check([](auto& list, auto& other) {
            list.clear();
            other.clear();
            list.swap(other);
        });
        check([](auto& list, auto& other) { list.splice(list.end(), other); });
        check([](auto& list, auto& other) {
            list.splice(list.end(), other, other.begin());
        });
        check([](auto& list, auto& other) {
            list.splice(list.begin(), other, other.begin(), other.end());
        });
        check([](auto& list, auto&) {
            // Splices the last elements to the front of the same list.
            list.splice(
                list.begin(),
                list,
                std::next(list.begin()),
                list.end()
            );
        });
        check([](auto& list, auto&) {
            list.erase(std::next(list.begin(), 2), list.end());
        });
        check([](auto& list, auto&) { list.insert(list.end(), {7, 8}); });
        check([](auto& list, auto&) { list.rotate_left(3); });
        check([](auto& list, auto&) { list.rotate_right(3); });
    }

    // ── Splice Tests ────────────────────────────────────────────────────────
    TEST_F(splice_tests, whole_list) {
        int_list list{1, 4};
        int_list other{2, 3};
        const auto it = other.begin();

        list.splice(std::next(list.begin()), other);

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 4));
        EXPECT_EQ(list.size(), 4u);
        EXPECT_TRUE(other.empty());
        EXPECT_EQ(std::next(list.begin()), it);

        list.splice(list.begin(), int_list{0});
        list.splice(list.end(), int_list{5});
        list.splice(list.begin(), other);

        EXPECT_THAT(list, ElementsAre(0, 1, 2, 3, 4, 5));
    }

    TEST_F(splice_tests, one_element) {
        int_list list{1, 3};
        int_list other{9, 2};

        list.splice(std::next(list.begin()), other, std::next(other.begin()));

        EXPECT_THAT(list, ElementsAre(1, 2, 3));
        EXPECT_THAT(other, ElementsAre(9));

        list.splice(list.end(), std::move(other), other.begin());

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 9));
        EXPECT_EQ(list.size(), 4u);
        EXPECT_TRUE(other.empty());
    }

    TEST_F(splice_tests, one_element__within_list) {
        int_list list{1, 2, 3};

        // Neither of these moves anything.
        list.splice(list.begin(), list, list.begin());
        list.splice(std::next(list.begin()), list, list.begin());

        EXPECT_THAT(list, ElementsAre(1, 2, 3));

        list.splice(list.begin(), list, std::prev(list.end()));

        EXPECT_THAT(list, ElementsAre(3, 1, 2));
        EXPECT_EQ(list.size(), 3u);
    }

    TEST_F(splice_tests, range) {
        int_list list{1, 5};
        int_list other{0, 2, 3, 9};

        list.splice(
            std::next(list.begin()),
            other,
            std::next(other.begin()),
            std::prev(other.end())
        );

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 5));
        EXPECT_THAT(other, ElementsAre(0, 9));
        EXPECT_EQ(list.size(), 4u);
        EXPECT_EQ(other.size(), 2u);

        // Empty ranges move nothing.
        list.splice(
            list.begin(),
            std::move(other),
            other.begin(),
            other.begin()
        );

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 5));
        EXPECT_THAT(other, ElementsAre(0, 9));
    }

    TEST_F(splice_tests, range__within_list) {
        int_list list{1, 2, 3, 4};
        const auto first = std::next(list.begin());
        const auto last = std::prev(list.end());

        // The range is already just before `last`.
        list.splice(last, list, first, last);

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 4));

        list.splice(list.begin(), list, first, last);

        EXPECT_THAT(list, ElementsAre(2, 3, 1, 4));

        list.splice(list.end(), list, first, last);

        EXPECT_THAT(list, ElementsAre(4, 2, 3, 1));
        EXPECT_EQ(list.size(), 4u);
    }

    // ── Ordering Tests ──────────────────────────────────────────────────────
    TEST_F(ordering_tests, merge__is_stable) {
        containers::circular_list<struct keyed> list{{1, 0}, {2, 1}, {4, 2}};
        containers::circular_list<struct keyed> other{
            {0, 3},
            {2, 4},
            {4, 5},
            {5, 6}
        };

        list.merge(other);

        EXPECT_THAT(
            list,
            ElementsAre(
                keyed{0, 3},
                keyed{1, 0},
                keyed{2, 1},
                keyed{2, 4},
                keyed{4, 2},
                keyed{4, 5},
                keyed{5, 6}
            )
        );
        EXPECT_EQ(list.size(), 7u);
        EXPECT_TRUE(other.empty());
    }

    TEST_F(ordering_tests, merge__comparison_count) {
        int_list list{1, 3, 5, 7};
        int_list other{2, 4, 6, 8};
        int comparisons = 0;

        list.merge(other, [&](int lhs, int rhs) {
            ++comparisons;
            return lhs < rhs;
        });

        EXPECT_THAT(list, ElementsAre(1, 2, 3, 4, 5, 6, 7, 8));
        EXPECT_LE(comparisons, 7);
    }

    TEST_F(ordering_tests, merge__empty_self_and_comparator) {
        int_list list;

        list.merge(int_list{3, 1}, std::greater<>());

        EXPECT_THAT(list, ElementsAre(3, 1));

        list.merge(int_list(), std::greater<>());
        list.merge(list, std::greater<>());

        EXPECT_THAT(list, ElementsAre(3, 1));

        int_list other{2};
        list.merge(other, std::greater<>());

        EXPECT_THAT(list, ElementsAre(3, 2, 1));
    }

    TEST_F(ordering_tests, sort__keeps_iterators) {
        int_list list{3, 1, 2};
        const auto it = list.begin();

        list.sort();

        EXPECT_THAT(list, ElementsAre(1, 2, 3));
        EXPECT_EQ(std::next(list.begin(), 2), it);

        list.sort(std::greater<>());

        EXPECT_THAT(list, ElementsAre(3, 2, 1));
    }

    TEST_F(ordering_tests, sort__matches_stable_sort) {
        std::mt19937 random(42);
        for (int size = 0; size < 70; ++size) {
            std::vector<struct keyed> expected;
            for (int i = 0; i < size; ++i) {
                expected.push_back({static_cast<int>(random() % 10), i});
            }
            containers::circular_list<struct keyed> list(
                std::from_range,
                expected
            );

            std::ranges::stable_sort(expected, {}, &keyed::key);
            list.sort();

            EXPECT_THAT(list, ::testing::ElementsAreArray(expected));
        }
    }

    TEST_F(ordering_tests, sort__comparison_count) {
        std::mt19937 random(7);
        int_list list;
        for (int i = 0; i < 1024; ++i) {
            list.push_front(static_cast<int>(random() % 1000));
        }

        int comparisons = 0;
        list.sort([&](int lhs, int rhs) {
            ++comparisons;
            return lhs < rhs;
        });

        EXPECT_TRUE(std::ranges::is_sorted(list));
        EXPECT_LE(comparisons, 1024 * 10);
    }

    // ── Allocator Tests ─────────────────────────────────────────────────────
    TEST_F(allocator_tests, copy_assignment__propagates) {
        struct allocation_stats stats;

        {
            const circular_list<int, propagating> src_list(
                {1, 2},
                propagating(&stats, 1)
            );
            circular_list<int, propagating> dst_list(
                {7, 8, 9},
                propagating(&stats, 2)
            );

            dst_list = src_list;

            EXPECT_EQ(dst_list.get_allocator().id, 1);
            EXPECT_THAT(dst_list, ElementsAre(1, 2));
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, copy_assignment__keeps_allocator) {
        struct allocation_stats stats;
        const circular_list<int, fixed> src_list({1, 2}, fixed(&stats, 1));
        circular_list<int, fixed> dst_list(fixed(&stats, 2));

        dst_list = src_list;

        EXPECT_EQ(dst_list.get_allocator().id, 2);
        EXPECT_THAT(dst_list, ElementsAre(1, 2));
    }

    TEST_F(allocator_tests, move_assignment__propagates) {
        struct allocation_stats stats;

        {
            circular_list<int, propagating> src_list(
                {1, 2},
                propagating(&stats, 1)
            );
            circular_list<int, propagating> dst_list(
                {9},
                propagating(&stats, 2)
            );
            const auto it = src_list.begin();

            dst_list = std::move(src_list);

            EXPECT_EQ(dst_list.get_allocator().id, 1);
            EXPECT_EQ(dst_list.begin(), it);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__equal_and_unequal) {
        struct allocation_stats stats;

        {
            circular_list<int, fixed> src_list({1, 2}, fixed(&stats, 1));
            circular_list<int, fixed> equal({9}, fixed(&stats, 1));
            circular_list<int, fixed> unequal({9}, fixed(&stats, 2));
            const auto it = src_list.begin();

            equal = std::move(src_list);

            EXPECT_EQ(equal.begin(), it);

            unequal = std::move(equal);

            EXPECT_NE(unequal.begin(), it);
            EXPECT_EQ(unequal.get_allocator().id, 2);
            EXPECT_THAT(unequal, ElementsAre(1, 2));
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        circular_list<int, propagating> lhs({1}, propagating(&stats, 1));
        circular_list<int, propagating> rhs({2}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        EXPECT_THAT(lhs, ElementsAre(2));
        static_assert(
            !std::is_nothrow_swappable_v<circular_list<int, fixed>>
        );
    }

    TEST_F(allocator_tests, polymorphic__reaches_elements) {
        // The allocator constructs each element, so a pmr string is given
        // the list's memory resource.
        std::pmr::monotonic_buffer_resource resource;
        containers::pmr::circular_list<std::pmr::string> list(&resource);

        list.emplace_front("a string too long for the small buffer");
        list.push_front("b");
        list.resize(3);

        for (const std::pmr::string& element : list) {
            EXPECT_EQ(element.get_allocator().resource(), &resource);
        }
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            containers::circular_list<int, fixed> list(fixed(&stats, 1));
            for (int i = 0; i < 50; ++i) {
                list.push_front(i % 7);
            }
            list.resize(200, 3);
            list.assign(100, 1);
            list.insert(list.begin(), 20, 2);
            list.sort();
            list.unique();
            list.insert(list.end(), {4, 5, 6});
            list.remove(5);
            list.erase(list.begin());
            containers::circular_list<int, fixed> copy(list, fixed(&stats, 3));
            copy = list;
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    // Each insertion that throws must leave the list exactly as it was, with
    // nothing leaked.
    TEST_F(exception_tests, inserting__throws) {
        throwing::countdown = -1;
        containers::circular_list<struct throwing> list{1, 2};
        const containers::circular_list<struct throwing> values{7, 8, 9};
        const struct throwing value(5);
        const int live = throwing::live;

        const auto expect_unchanged = [&](const int fail_at, auto&& insert) {
            throwing::countdown = fail_at;
            EXPECT_THROW(insert(), std::runtime_error);
            throwing::countdown = -1;
            EXPECT_THAT(list, ElementsAre(1, 2));
            EXPECT_EQ(list.size(), 2u);
            EXPECT_EQ(throwing::live, live);
        };

        expect_unchanged(1, [&] { list.push_front(value); });
        expect_unchanged(1, [&] { list.push_back(value); });
        expect_unchanged(1, [&] { list.insert(list.begin(), value); });
        expect_unchanged(3, [&] { list.insert(list.begin(), 3, value); });
        expect_unchanged(3, [&] {
            list.insert(list.end(), values.begin(), values.end());
        });
        expect_unchanged(2, [&] { list.prepend_range(values); });
        expect_unchanged(2, [&] { list.append_range(values); });
        expect_unchanged(2, [&] { list.resize(5, value); });
    }

    TEST_F(exception_tests, constructor__throws) {
        throwing::countdown = -1;
        const struct throwing value(5);
        const int live = throwing::live;

        throwing::countdown = 3;

        EXPECT_THROW(
            circular_list<struct throwing>(4, value),
            std::runtime_error
        );
        throwing::countdown = -1;
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, comparator__throws) {
        // The order is unspecified afterwards, but no element may be lost.
        for (int fail_at = 1; fail_at <= 12; ++fail_at) {
            int_list list{5, 3, 8, 1, 7, 2, 6, 4};
            int countdown = fail_at;
            const auto compare = [&](int lhs, int rhs) {
                if (--countdown == 0) {
                    throw std::runtime_error("compare");
                }
                return lhs < rhs;
            };

            EXPECT_THROW(list.sort(compare), std::runtime_error);
            EXPECT_THAT(
                list,
                ::testing::UnorderedElementsAre(1, 2, 3, 4, 5, 6, 7, 8)
            );
            EXPECT_EQ(list.size(), 8u);
        }
    }

    TEST_F(exception_tests, merge_comparator__throws) {
        // Every element stays in one list or the other, and both sizes are
        // right.
        for (int fail_at = 1; fail_at <= 5; ++fail_at) {
            int_list list{1, 3, 5};
            int_list other{2, 4, 6};
            int countdown = fail_at;

            EXPECT_THROW(
                list.merge(other, [&](int lhs, int rhs) {
                    if (--countdown == 0) {
                        throw std::runtime_error("compare");
                    }
                    return lhs < rhs;
                }),
                std::runtime_error
            );
            EXPECT_EQ(list.size() + other.size(), 6u);
            EXPECT_EQ(
                std::distance(list.begin(), list.end()),
                std::ssize(list)
            );
            EXPECT_EQ(
                std::distance(other.begin(), other.end()),
                std::ssize(other)
            );
        }
    }

    TEST_F(exception_tests, predicate__throws) {
        const auto value = std::make_shared<int>(1);

        {
            containers::circular_list<std::shared_ptr<int>> list(4, value);
            int calls = 0;

            EXPECT_THROW(
                list.remove_if([&](const auto&) {
                    if (++calls == 3) {
                        throw std::runtime_error("predicate");
                    }
                    return true;
                }),
                std::runtime_error
            );
            EXPECT_EQ(list.size(), 2u);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, builds_at_compile_time) {
        static_assert([] {
            int_list list{5, 3, 4};
            list.push_front(1);
            list.insert(list.end(), 2, list.front());
            list.sort();
            int_list copy = list;
            copy.unique();
            copy.reverse();
            copy.resize(5, 9);
            return list == int_list{1, 1, 1, 3, 4, 5} &&
                copy == int_list{5, 4, 3, 1, 9} &&
                list < copy;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, splices_and_merges_at_compile_time) {
        static_assert([] {
            int_list list{1, 4};
            int_list other{2, 3, 5};
            list.merge(other);
            other = std::move(list);
            list.splice(
                list.cbegin(),
                other,
                std::next(other.begin()),
                other.end()
            );
            list.erase(std::next(list.begin()));
            return other == int_list{1} && list == int_list{2, 4, 5};
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, nested_lists_at_compile_time) {
        // Elements that own memory, inserted and removed by reference to an
        // element of the same list. A constant expression can't read freed
        // memory, so this also checks the aliasing handling.
        static_assert([] {
            containers::circular_list<int_list> list{{1}, {2, 2}, {1}};
            list.push_front(*std::next(list.begin()));
            const auto removed = list.remove(list.front());
            return removed == 2 &&
                list == containers::circular_list<int_list>{{1}, {1}};
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase__removes_matching) {
        int_list list{1, 2, 1, 3, 1};

        EXPECT_EQ(containers::erase(list, 1), 3u);
        EXPECT_THAT(list, ElementsAre(2, 3));
        EXPECT_EQ(containers::erase(list, 7L), 0u);
    }

    TEST_F(function_tests, erase_if__removes_matching) {
        int_list list{1, 2, 3, 4};

        EXPECT_EQ(
            containers::erase_if(list, [](int x) { return x % 2 == 0; }),
            2u
        );
        EXPECT_THAT(list, ElementsAre(1, 3));
    }

    TEST_F(function_tests, swap__free_function) {
        int_list lhs{1};
        int_list rhs{2, 3};

        using std::swap;
        swap(lhs, rhs);

        EXPECT_THAT(lhs, ElementsAre(2, 3));
        EXPECT_THAT(rhs, ElementsAre(1));
    }

    TEST_F(function_tests, incomplete_element_type) {
        struct tree root;
        root.children.resize(2);
        root.children.front().children.push_front(tree{7, {}});

        EXPECT_EQ(root.children.front().children.front().value, 7);
    }

    TEST_F(function_tests, interface__matches_std) {
        // Runs the same calls on both lists, so this fails to compile, or
        // gives different results, wherever the two interfaces differ.
        const auto exercise = [](auto list) {
            std::vector<long> log;
            const auto note = [&](const auto value) {
                log.push_back(static_cast<long>(value));
            };

            std::mt19937 random(1);
            for (int step = 0; step < 3000; ++step) {
                const int value = static_cast<int>(random() % 20);
                const auto length = std::ssize(list);
                const auto offset =
                    static_cast<std::ptrdiff_t>(random()) % (length + 1);
                const auto position = std::next(list.cbegin(), offset);

                auto other = list;
                switch (random() % 15) {
                case 0: list.push_front(value); break;
                case 1: list.push_back(value); break;
                case 2: note(*list.insert(position, value)); break;
                case 3: note(*list.insert(position, 3, value)); break;
                case 4: note(*list.insert(position, {1, 2})); break;
                case 5:
                    if (offset != length) {
                        note(list.erase(position) == list.end());
                    }
                    break;
                case 6: list.erase(position, list.cend()); break;
                case 7: note(list.remove(value)); break;
                case 8: note(list.unique()); break;
                case 9: list.sort(); break;
                case 10: list.reverse(); break;
                case 11:
                    list.sort();
                    other.sort();
                    list.merge(other);
                    list.resize(std::min<std::size_t>(length + 2, 40));
                    break;
                case 12:
                    other.resize(4, value);
                    list.splice(
                        position,
                        other,
                        std::next(other.cbegin()),
                        other.cend()
                    );
                    note(other.size());
                    break;
                case 13:
                    // The target can't be one of the elements moved.
                    if (offset != 0) {
                        list.splice(
                            list.cbegin(),
                            list,
                            position,
                            list.cend()
                        );
                    }
                    break;
                case 14:
                    list.swap(other);
                    list.insert(list.cbegin(), other.begin(), other.end());
                    list.resize(std::min<std::size_t>(list.size(), 40));
                    break;
                }

                note(list.size());
                for (const int element : list | std::views::reverse) {
                    note(element);
                }
                for (const int element : list) {
                    note(element);
                }
                note(-1);
            }
            return log;
        };

        // Not `EXPECT_EQ`, which takes minutes to print logs this long.
        EXPECT_TRUE(exercise(int_list{1, 2}) == exercise(std::list{1, 2}));
    }
} // namespace containers::circular_list_testing
