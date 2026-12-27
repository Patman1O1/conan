// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <bit>
#include <compare>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <memory_resource>
#include <numeric>
#include <random>
#include <ranges>
#include <set>
#include <sstream>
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
#include <containers/set.hpp>

namespace containers::set_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::set;
    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class lookup_tests : public ::testing::Test {};

        class node_handle_tests : public ::testing::Test {};

        class shape_tests : public ::testing::Test {};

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

            // A copied set gets an allocator with an id 100 higher, so
            // tests can see this was called.
            [[nodiscard]]
            auto select_on_container_copy_construction() const
                -> struct test_allocator {
                return test_allocator(this->stats, this->id + 100);
            }
        };

        // ── `struct throwing` Definition ────────────────────────────────────
        // Copies and moves count down `countdown`, and the one that reaches 0
        // throws. `live` counts objects not yet destroyed.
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
                : value(std::exchange(other.value, 0)) {
                tick();
                ++live;
            }

            // ── Destructor ──────────────────────────────────────────────────
            ~throwing() { --live; }

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<=>(
                const struct throwing&,
                const struct throwing&
            ) noexcept = default;
        };

        // ── `struct pinned` Definition ──────────────────────────────────────
        // Can't be copied or moved, so it must stay in one node.
        struct pinned {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit pinned(const int value) noexcept : value(value) {}

            pinned(const struct pinned&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct pinned&) -> struct pinned& = delete;

            [[nodiscard]]
            friend auto operator<=>(
                const struct pinned&,
                const struct pinned&
            ) noexcept = default;
        };

        // ── `struct less_only` Definition ───────────────────────────────────
        // Has `<` but not `<=>` or `==`, so it is ordered with `<`.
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

        // ── `struct tens` Definition ────────────────────────────────────────
        // Stands for every int with this many tens.
        struct tens {
            // ── Fields ──────────────────────────────────────────────────────
            int value;
        };

        // ── `struct tens_less` Definition ───────────────────────────────────
        // Transparent, and finds many ints equivalent to one `tens`.
        struct tens_less {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(const int lhs, const int rhs) const -> bool {
                return lhs < rhs;
            }

            [[nodiscard]]
            auto operator()(
                const int lhs,
                const struct tens& rhs
            ) const -> bool {
                return lhs / 10 < rhs.value;
            }

            [[nodiscard]]
            auto operator()(
                const struct tens& lhs,
                const int rhs
            ) const -> bool {
                return lhs.value < rhs / 10;
            }
        };

        // ── `struct text` Definition ────────────────────────────────────────
        // Counts how many are made, to show when a lookup or insertion makes
        // one it doesn't need.
        struct text {
            // ── Fields ──────────────────────────────────────────────────────
            static inline int made = 0;

            std::string value;

            // ── Constructors ────────────────────────────────────────────────
            explicit text(const std::string_view value) : value(value) {
                ++made;
            }
        };

        // ── `struct text_less` Definition ───────────────────────────────────
        struct text_less {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;

            // ── Static Methods ──────────────────────────────────────────────
            [[nodiscard]]
            static auto view(const struct text& key) -> std::string_view {
                return key.value;
            }

            [[nodiscard]]
            static auto view(const std::string_view key) -> std::string_view {
                return key;
            }

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(
                const auto& lhs,
                const auto& rhs
            ) const -> bool {
                return view(lhs) < view(rhs);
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
            auto operator()(const int lhs, const int rhs) const -> bool {
                ++*this->calls;
                if (this->countdown != nullptr && --*this->countdown == 0) {
                    throw std::runtime_error("compare");
                }
                return lhs < rhs;
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_set = set<int>;

        using string_set = set<std::string>;

        using descending = set<int, std::greater<int>>;

        using dynamic_order =
            set<int, std::function<bool(int, int)>>;

        using text_set = set<struct text, struct text_less>;

        using counted_set = set<int, struct counting_less>;

        using propagating = struct test_allocator<int, true>;

        using fixed = struct test_allocator<int, false>;

        using propagating_set =
            set<int, std::less<int>, propagating>;

        using fixed_set = set<int, std::less<int>, fixed>;

        // ── `struct counted_checker` Definition ─────────────────────────────
        // A set that can tell how tall it is, from how many comparisons it
        // takes to look up its elements.
        struct counted_checker {
            // ── Fields ──────────────────────────────────────────────────────
            int calls = 0;

            counted_set keys{counting_less{&calls}};

            // ── Constructors ────────────────────────────────────────────────
            counted_checker() = default;

            // The set points to `calls`, so this must stay in place.
            counted_checker(const struct counted_checker&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct counted_checker&
            ) -> struct counted_checker& = delete;

            // ── Methods ─────────────────────────────────────────────────────
            // Expects the tree inside to be no taller than a red-black tree of
            // its size can be.
            void expect_short() {
                // A tree with `n` black nodes on every path has at least
                // `2^n - 1` nodes, and at most `n` more on a path are red.
                const int tallest =
                    2 * (std::bit_width(this->keys.size() + 1) - 1);

                for (const int element : this->keys) {
                    this->calls = 0;
                    std::ignore = this->keys.contains(element);

                    // One for each level, and one to see that it's equal.
                    ASSERT_LE(this->calls, tallest + 1);
                }
            }
        };

        // ── Functions ───────────────────────────────────────────────────────
        // The numbers from 0 up to `size` in a fixed random order.
        [[nodiscard]]
        auto shuffled(const int size) -> std::vector<int> {
            std::vector<int> values(static_cast<std::size_t>(size));
            std::iota(values.begin(), values.end(), 0);
            std::ranges::shuffle(values, std::mt19937(42));
            return values;
        }

        // Expects `keys` to hold `values`, whichever way it is read.
        void expect_holds(const auto& keys, const std::vector<int>& values) {
            EXPECT_EQ(keys.size(), values.size());
            EXPECT_EQ(keys.empty(), values.empty());
            EXPECT_TRUE(std::ranges::equal(keys, values));
            EXPECT_TRUE(
                std::ranges::equal(
                    keys | std::views::reverse,
                    values | std::views::reverse
                )
            );
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<int_set::key_type, int>);
        static_assert(std::is_same_v<int_set::value_type, int>);
        static_assert(std::is_same_v<int_set::key_compare, std::less<int>>);
        static_assert(std::is_same_v<int_set::value_compare, std::less<int>>);
        static_assert(
            std::is_same_v<int_set::allocator_type, std::allocator<int>>
        );
        static_assert(std::is_same_v<int_set::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_set::difference_type, std::ptrdiff_t>
        );
        static_assert(std::is_same_v<int_set::reference, int&>);
        static_assert(std::is_same_v<int_set::const_reference, const int&>);
        static_assert(std::is_same_v<int_set::pointer, int*>);
        static_assert(std::is_same_v<int_set::const_pointer, const int*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, ranges_and_iterators) {
        static_assert(std::ranges::bidirectional_range<int_set>);
        static_assert(std::ranges::sized_range<const int_set>);
        static_assert(std::ranges::common_range<const int_set>);
        static_assert(sizeof(int_set::iterator) == sizeof(void*));
        static_assert(
            std::is_same_v<
                int_set::reverse_iterator,
                std::reverse_iterator<int_set::iterator>
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pmr_alias) {
        static_assert(
            std::is_same_v<
                containers::pmr::set<int>,
                set<
                    int,
                    std::less<int>,
                    std::pmr::polymorphic_allocator<int>
                >
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_set keys;

        expect_holds(keys, {});
        static_assert(std::is_nothrow_default_constructible_v<int_set>);
    }

    TEST_F(constructor_tests, comparator_and_allocator_constructors) {
        struct allocation_stats stats;
        dynamic_order keys{std::function<bool(int, int)>(std::greater<>())};
        const fixed_set with_allocator(fixed(&stats, 7));

        keys.insert({1, 3, 2});

        expect_holds(keys, {3, 2, 1});
        EXPECT_EQ(with_allocator.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 0);
        static_assert(!std::is_convertible_v<std::less<int>, int_set>);
        static_assert(!std::is_convertible_v<std::allocator<int>, int_set>);
    }

    TEST_F(constructor_tests, iterator_constructor) {
        const std::vector<int> values{3, 1, 3, 2};
        std::istringstream input("6 4 5 4");
        struct allocation_stats stats;

        expect_holds(int_set(values.begin(), values.end()), {1, 2, 3});
        expect_holds(
            int_set(
                std::istream_iterator<int>(input),
                std::istream_iterator<int>()
            ),
            {4, 5, 6}
        );
        expect_holds(
            descending(values.begin(), values.end(), std::greater<int>()),
            {3, 2, 1}
        );
        expect_holds(
            fixed_set(values.begin(), values.end(), fixed(&stats, 1)),
            {1, 2, 3}
        );
    }

    TEST_F(constructor_tests, from_range_constructor) {
        const std::vector<int> values{3, 1, 3, 2};
        std::istringstream input("6 4 5");
        struct allocation_stats stats;

        expect_holds(int_set(std::from_range, values), {1, 2, 3});
        expect_holds(
            int_set(std::from_range, std::views::istream<int>(input)),
            {4, 5, 6}
        );
        expect_holds(
            descending(std::from_range, values, std::greater<int>()),
            {3, 2, 1}
        );
        expect_holds(
            fixed_set(std::from_range, values, fixed(&stats, 1)),
            {1, 2, 3}
        );
    }

    TEST_F(constructor_tests, initializer_list_constructor) {
        struct allocation_stats stats;

        expect_holds(int_set{2, 3, 1, 2}, {1, 2, 3});
        expect_holds(fixed_set({2, 1}, fixed(&stats, 1)), {1, 2});
    }

    TEST_F(constructor_tests, copy_constructor) {
        const std::vector<int> values = shuffled(200);
        const int_set src_set(std::from_range, values);
        int_set dst_set = src_set;

        EXPECT_EQ(dst_set, src_set);

        dst_set.erase(5);

        EXPECT_TRUE(src_set.contains(5));
        EXPECT_EQ(dst_set.size(), 199u);
        expect_holds(int_set(int_set()), {});
    }

    TEST_F(constructor_tests, move_constructor__keeps_nodes) {
        int_set src_set{2, 1, 3};
        const auto it = src_set.begin();
        const int_set dst_set = std::move(src_set);

        EXPECT_EQ(dst_set.begin(), it);
        expect_holds(dst_set, {1, 2, 3});
        expect_holds(src_set, {});
        static_assert(std::is_nothrow_move_constructible_v<int_set>);

        src_set.insert({5, 4});

        expect_holds(src_set, {4, 5});
    }

    TEST_F(constructor_tests, move_constructor__leaves_comparator) {
        dynamic_order src_set({1, 2}, std::greater<>());
        const dynamic_order dst_set = std::move(src_set);

        src_set.insert({3, 4});

        expect_holds(dst_set, {2, 1});
        expect_holds(src_set, {4, 3});
    }

    TEST_F(constructor_tests, deduction_guides) {
        const std::vector<int> values{1, 2};
        const std::greater<int> comp;
        const std::pmr::polymorphic_allocator<int> alloc;
        using pmr_set = containers::pmr::set<int>;
        using pmr_descending =
            containers::pmr::set<int, std::greater<int>>;

        const set a(values.begin(), values.end());
        const set b(values.begin(), values.end(), comp);
        const set c(values.begin(), values.end(), alloc);
        const set d(values.begin(), values.end(), comp, alloc);
        const set e(std::from_range, values);
        const set f(std::from_range, values, comp);
        const set g(std::from_range, values, alloc);
        const set h(std::from_range, values, comp, alloc);
        const set i{1, 2};
        const set j({1, 2}, comp);
        const set k({1, 2}, alloc);
        const set l({1, 2}, comp, alloc);

        static_assert(std::is_same_v<decltype(a), const int_set>);
        static_assert(std::is_same_v<decltype(b), const descending>);
        static_assert(std::is_same_v<decltype(c), const pmr_set>);
        static_assert(std::is_same_v<decltype(d), const pmr_descending>);
        static_assert(std::is_same_v<decltype(e), const int_set>);
        static_assert(std::is_same_v<decltype(f), const descending>);
        static_assert(std::is_same_v<decltype(g), const pmr_set>);
        static_assert(std::is_same_v<decltype(h), const pmr_descending>);
        static_assert(std::is_same_v<decltype(i), const int_set>);
        static_assert(std::is_same_v<decltype(j), const descending>);
        static_assert(std::is_same_v<decltype(k), const pmr_set>);
        static_assert(std::is_same_v<decltype(l), const pmr_descending>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto first = std::make_shared<int>(1);
        const auto second = std::make_shared<int>(2);

        {
            const set<std::shared_ptr<int>> keys{first, second};

            EXPECT_EQ(first.use_count(), 2);
        }

        EXPECT_EQ(first.use_count(), 1);
        EXPECT_EQ(second.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment) {
        const dynamic_order src_set({1, 2, 3}, std::greater<>());
        dynamic_order dst_set({7, 8}, std::less<>());

        dst_set = src_set;
        dst_set.insert(4);

        expect_holds(dst_set, {4, 3, 2, 1});
        expect_holds(src_set, {3, 2, 1});

        const auto& self = dst_set;
        dst_set = self;

        expect_holds(dst_set, {4, 3, 2, 1});
    }

    TEST_F(operator_tests, move_assignment__keeps_nodes) {
        int_set src_set{2, 1, 3};
        int_set dst_set{9};
        const auto it = src_set.begin();

        dst_set = std::move(src_set);

        EXPECT_EQ(dst_set.begin(), it);
        expect_holds(dst_set, {1, 2, 3});
        expect_holds(src_set, {});
        static_assert(std::is_nothrow_move_assignable_v<int_set>);

        auto& self = dst_set;
        dst_set = std::move(self);

        expect_holds(dst_set, {1, 2, 3});
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_set keys{1, 2};

        keys = {5, 4, 5};

        expect_holds(keys, {4, 5});
    }

    TEST_F(operator_tests, equality__ignores_shape) {
        EXPECT_EQ((int_set{1, 2, 3}), (int_set{2, 3, 1}));
        EXPECT_NE((int_set{1, 2}), (int_set{1, 2, 3}));
        EXPECT_NE((int_set{1, 2}), (int_set{1, 3}));
        static_assert(!std::equality_comparable<set<struct less_only>>);
    }

    TEST_F(operator_tests, three_way__is_lexicographical) {
        EXPECT_LT((int_set{1, 2}), (int_set{1, 3}));
        EXPECT_LT((int_set{1, 2}), (int_set{1, 2, 3}));
        EXPECT_GT((int_set{2}), (int_set{1, 9}));

        const set<struct less_only> lhs{{1}, {2}};
        const set<struct less_only> rhs{{1}, {3}};

        EXPECT_TRUE(lhs < rhs);
        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        static_assert(
            std::is_same_v<
                decltype(int_set() <=> int_set()),
                std::strong_ordering
            >
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, observers) {
        const descending keys{1, 2};

        EXPECT_TRUE(keys.key_comp()(2, 1));
        EXPECT_TRUE(keys.value_comp()(2, 1));
        EXPECT_GT(keys.max_size(), 1'000'000u);
        EXPECT_EQ(keys.cbegin(), keys.begin());
        EXPECT_EQ(keys.cend(), keys.end());
        EXPECT_EQ(*keys.rbegin(), 1);
        EXPECT_EQ(*keys.crbegin(), 1);
        EXPECT_EQ(std::distance(keys.rbegin(), keys.rend()), 2);
        EXPECT_EQ(keys.crend(), keys.rend());
    }

    TEST_F(method_tests, insert__reports_whether_inserted) {
        string_set keys;
        const std::string value = "b";

        const auto [first, first_inserted] = keys.insert(value);
        const auto [second, second_inserted] = keys.insert("b");
        const auto [third, third_inserted] = keys.insert(std::string("a"));

        EXPECT_TRUE(first_inserted);
        EXPECT_FALSE(second_inserted);
        EXPECT_EQ(second, first);
        EXPECT_TRUE(third_inserted);
        EXPECT_EQ(third, keys.begin());
        EXPECT_THAT(keys, ElementsAre("a", "b"));
    }

    TEST_F(method_tests, insert__duplicate_keeps_argument) {
        set<std::string> keys{"a long enough string to move"};
        std::string value = "a long enough string to move";

        keys.insert(std::move(value));
        keys.insert(keys.begin(), std::move(value));

        EXPECT_EQ(value, "a long enough string to move");
    }

    TEST_F(method_tests, insert__hint_never_changes_result) {
        for (int hint = 0; hint <= 5; ++hint) {
            for (int value = 0; value <= 10; ++value) {
                int_set keys{5, 1, 7, 3, 9};
                std::set<int> expected{1, 3, 5, 7, 9};
                expected.insert(value);

                const auto it = keys.insert(
                    std::next(keys.begin(), hint),
                    value
                );

                EXPECT_EQ(*it, value);
                expect_holds(keys, {expected.begin(), expected.end()});
            }
        }
    }

    TEST_F(method_tests, insert__good_hint_is_fast) {
        int calls = 0;
        counted_set keys(counting_less{&calls});

        // Every key goes at the end, which the hint says.
        for (int i = 0; i < 1000; ++i) {
            keys.insert(keys.end(), i);
        }

        EXPECT_LE(calls, 1000);

        calls = 0;
        const std::vector<int> sorted(keys.begin(), keys.end());
        const counted_set copy(
            std::from_range,
            sorted,
            counting_less{&calls}
        );

        EXPECT_LE(calls, 1000);
    }

    TEST_F(method_tests, insert__ranges) {
        int_set keys{5};
        const std::vector<int> values{3, 5, 1};

        keys.insert(values.begin(), values.end());
        keys.insert({4, 4, 9});
        keys.insert_range(std::views::iota(0, 3));

        expect_holds(keys, {0, 1, 2, 3, 4, 5, 9});

        // Elements made from another type.
        string_set strings;
        const std::vector<const char*> literals{"b", "a", "b"};
        strings.insert_range(literals);

        EXPECT_THAT(strings, ElementsAre("a", "b"));
    }

    TEST_F(method_tests, insert__moves_from_range) {
        std::vector<std::unique_ptr<int>> values;
        values.push_back(std::make_unique<int>(1));
        const int* const element = values.front().get();

        const set<std::unique_ptr<int>> keys(
            std::from_range,
            values | std::views::as_rvalue
        );

        EXPECT_EQ(keys.begin()->get(), element);
    }

    TEST_F(method_tests, emplace) {
        string_set keys;

        const auto [it, inserted] = keys.emplace(3, 'x');

        EXPECT_EQ(*it, "xxx");
        EXPECT_TRUE(inserted);
        EXPECT_FALSE(keys.emplace("xxx").second);
        EXPECT_EQ(*keys.emplace_hint(keys.begin(), "a"), "a");
        EXPECT_EQ(keys.emplace_hint(keys.end(), "a"), keys.begin());
        EXPECT_THAT(keys, ElementsAre("a", "xxx"));
    }

    TEST_F(method_tests, pinned_elements) {
        // Nothing here may need to copy or move an element.
        set<struct pinned> keys;
        for (const int value : {5, 2, 8, 6, 9}) {
            keys.emplace(value);
        }
        keys.emplace_hint(keys.end(), 10);
        keys.erase(keys.begin());
        keys.insert(keys.extract(keys.begin()));

        auto moved = std::move(keys);
        keys = std::move(moved);
        swap(keys, moved);
        keys.merge(moved);
        const set<struct pinned> with_allocator(
            std::move(keys),
            std::allocator<struct pinned>()
        );

        EXPECT_EQ(with_allocator.size(), 5u);
        EXPECT_EQ(with_allocator.begin()->value, 5);
    }

    TEST_F(method_tests, erase__every_position) {
        // Between them, these erase nodes with every arrangement of children.
        const std::vector<int> values = shuffled(40);
        for (int erased = 0; erased < 40; ++erased) {
            int_set keys(std::from_range, values);
            std::set<int> expected(values.begin(), values.end());
            expected.erase(erased);

            const auto it = keys.erase(keys.find(erased));

            EXPECT_EQ(it, keys.upper_bound(erased));
            expect_holds(keys, {expected.begin(), expected.end()});
        }
    }

    TEST_F(method_tests, erase__keeps_other_iterators) {
        int_set keys(std::from_range, shuffled(100));
        std::vector<int_set::iterator> kept;
        for (auto it = keys.begin(); it != keys.end(); ++it) {
            if (*it % 2 == 1) {
                kept.push_back(it);
            }
        }

        for (int i = 0; i < 100; i += 2) {
            EXPECT_EQ(keys.erase(i), 1u);
        }

        EXPECT_TRUE(
            std::ranges::equal(
                kept,
                std::views::iota(0, 50),
                [](const auto it, const int i) { return *it == 2 * i + 1; }
            )
        );
        EXPECT_EQ(std::next(kept.front()), kept.at(1));
    }

    TEST_F(method_tests, erase__range_and_key) {
        int_set keys{4, 2, 6, 1, 3, 5, 7};

        const auto it = keys.erase(keys.find(2), keys.find(5));

        EXPECT_EQ(*it, 5);
        expect_holds(keys, {1, 5, 6, 7});
        EXPECT_EQ(keys.erase(4), 0u);
        EXPECT_EQ(keys.erase(5), 1u);

        // The key may be the element itself.
        EXPECT_EQ(keys.erase(*keys.begin()), 1u);
        expect_holds(keys, {6, 7});

        EXPECT_EQ(keys.erase(keys.begin(), keys.begin()), keys.begin());
        EXPECT_EQ(keys.erase(keys.begin(), keys.end()), keys.end());
        expect_holds(keys, {});
    }

    TEST_F(method_tests, clear) {
        int_set keys(std::from_range, shuffled(100));

        keys.clear();
        keys.clear();

        expect_holds(keys, {});

        keys.insert(1);

        expect_holds(keys, {1});
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        dynamic_order lhs({1, 2}, std::less<>());
        dynamic_order rhs({3, 4, 5}, std::greater<>());
        const auto it = lhs.begin();

        lhs.swap(rhs);
        lhs.insert(6);
        rhs.insert(0);

        EXPECT_EQ(*it, 1);
        expect_holds(lhs, {6, 5, 4, 3});
        expect_holds(rhs, {0, 1, 2});

        dynamic_order empty;
        empty.swap(rhs);

        expect_holds(rhs, {});
        expect_holds(empty, {0, 1, 2});

        empty.swap(empty);

        expect_holds(empty, {0, 1, 2});
        static_assert(std::is_nothrow_swappable_v<int_set>);
    }

    // ── Lookup Tests ────────────────────────────────────────────────────────
    TEST_F(lookup_tests, matches_set) {
        int_set keys;
        std::set<int> expected;
        for (const int value : shuffled(50)) {
            keys.insert(value * 2);
            expected.insert(value * 2);
        }

        const auto offset = [&](const auto it) {
            return std::distance(keys.begin(), it);
        };
        const auto expected_offset = [&](const auto it) {
            return std::distance(expected.begin(), it);
        };

        for (int key = -1; key <= 100; ++key) {
            EXPECT_EQ(offset(keys.find(key)),
                      expected_offset(expected.find(key)));
            EXPECT_EQ(offset(keys.lower_bound(key)),
                      expected_offset(expected.lower_bound(key)));
            EXPECT_EQ(offset(keys.upper_bound(key)),
                      expected_offset(expected.upper_bound(key)));
            EXPECT_EQ(keys.count(key), expected.count(key));
            EXPECT_EQ(keys.contains(key), expected.contains(key));

            const auto [first, last] = keys.equal_range(key);
            EXPECT_EQ(first, keys.lower_bound(key));
            EXPECT_EQ(last, keys.upper_bound(key));
        }
    }

    TEST_F(lookup_tests, empty_set) {
        const int_set keys;

        EXPECT_EQ(keys.find(1), keys.end());
        EXPECT_EQ(keys.lower_bound(1), keys.end());
        EXPECT_EQ(keys.upper_bound(1), keys.end());
        EXPECT_FALSE(keys.contains(1));
        EXPECT_EQ(keys.count(1), 0u);
    }

    TEST_F(lookup_tests, transparent__makes_no_key) {
        text_set keys;
        keys.emplace("a");
        keys.emplace("b");
        text::made = 0;

        const std::string_view key = "b";
        const text_set& view = keys;

        EXPECT_EQ(view.find(key), std::next(view.begin()));
        EXPECT_TRUE(view.contains(key));
        EXPECT_EQ(view.count(key), 1u);
        EXPECT_EQ(view.lower_bound(key), view.find(key));
        EXPECT_EQ(view.upper_bound(key), view.end());
        EXPECT_EQ(view.equal_range(key).second, view.end());
        EXPECT_FALSE(keys.insert(key).second);
        EXPECT_EQ(keys.insert(keys.begin(), key), keys.find(key));
        EXPECT_EQ(keys.erase(key), 1u);
        EXPECT_FALSE(keys.extract(key));
        EXPECT_EQ(text::made, 0);

        // Inserting makes the one element it needs.
        EXPECT_TRUE(keys.insert(key).second);
        const auto it = keys.insert(keys.end(), std::string_view("c"));
        EXPECT_EQ(it, std::prev(keys.end()));
        EXPECT_EQ(text::made, 2);
    }

    TEST_F(lookup_tests, transparent__many_equivalent) {
        set<int, struct tens_less> keys;
        for (const int value : shuffled(50)) {
            keys.insert(value);
        }

        EXPECT_EQ(keys.count(tens{2}), 10u);
        EXPECT_EQ(*keys.find(tens{2}), 20);
        EXPECT_EQ(*keys.lower_bound(tens{2}), 20);
        EXPECT_EQ(*keys.upper_bound(tens{2}), 30);
        EXPECT_EQ(keys.erase(tens{2}), 10u);
        EXPECT_EQ(keys.erase(tens{9}), 0u);
        EXPECT_EQ(keys.size(), 40u);
        EXPECT_FALSE(keys.contains(tens{2}));
        EXPECT_EQ(keys.extract(tens{3}).value(), 30);
    }

    TEST_F(lookup_tests, transparent__iterators_stay_iterators) {
        set<int, std::less<>> keys{1, 2, 3, 4};
        set<int, std::less<>> other;

        // Neither the iterators nor the pair of them are taken as keys.
        other.insert(keys.begin(), keys.end());
        auto it = keys.begin();
        keys.erase(it);
        std::ignore = keys.extract(keys.begin());

        expect_holds(keys, {3, 4});
        expect_holds(other, {1, 2, 3, 4});
    }

    // ── Node Handle Tests ───────────────────────────────────────────────────
    TEST_F(node_handle_tests, extract_and_insert__keep_element) {
        int_set keys{2, 1, 3};
        const int* const element = &*keys.begin();

        auto node = keys.extract(keys.begin());

        EXPECT_EQ(&node.value(), element);
        expect_holds(keys, {2, 3});

        node.value() = 9;
        const auto [position, inserted, rest] = keys.insert(std::move(node));

        EXPECT_TRUE(inserted);
        EXPECT_EQ(&*position, element);
        EXPECT_TRUE(rest.empty());
        EXPECT_TRUE(node.empty());
        expect_holds(keys, {2, 3, 9});
    }

    TEST_F(node_handle_tests, insert__duplicate_or_empty) {
        int_set keys{1, 2};
        int_set other{2};

        auto result = keys.insert(other.extract(2));

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, keys.find(2));
        EXPECT_EQ(result.node.value(), 2);

        result = keys.insert(int_set::node_type());

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, keys.end());
        EXPECT_TRUE(result.node.empty());
        EXPECT_TRUE(keys.extract(7).empty());
    }

    TEST_F(node_handle_tests, insert__hint) {
        int_set keys{1, 3};
        int_set other{2, 3};
        auto unique = other.extract(2);
        auto duplicate = other.extract(3);

        EXPECT_EQ(*keys.insert(keys.find(3), std::move(unique)), 2);
        EXPECT_EQ(
            keys.insert(keys.end(), std::move(duplicate)),
            keys.find(3)
        );
        EXPECT_TRUE(unique.empty());
        EXPECT_EQ(duplicate.value(), 3);
        EXPECT_EQ(
            keys.insert(keys.begin(), int_set::node_type()),
            keys.end()
        );
        expect_holds(keys, {1, 2, 3});
    }

    TEST_F(node_handle_tests, merge__other_comparator) {
        int_set keys{1, 3, 5};
        descending source{1, 2, 5, 6};
        const auto it = source.find(6);

        keys.merge(source);

        expect_holds(keys, {1, 2, 3, 5, 6});
        expect_holds(source, {5, 1});
        EXPECT_EQ(it, std::prev(keys.end()));

        keys.merge(descending{9, 0});
        keys.merge(keys);

        expect_holds(keys, {0, 1, 2, 3, 5, 6, 9});
    }

    // ── Shape Tests ─────────────────────────────────────────────────────────
    TEST_F(shape_tests, sorted_insertion__stays_short) {
        // These orders make a tree that doesn't rebalance into a chain.
        constexpr int size = 1'000;
        counted_checker up;
        counted_checker down;
        counted_checker inward;
        for (int i = 0; i < size; ++i) {
            up.keys.insert(i);
            down.keys.insert(size - i);
            inward.keys.insert(i % 2 == 0 ? i : 2 * size - i);
            up.expect_short();
            down.expect_short();
            inward.expect_short();
        }
    }

    TEST_F(shape_tests, hinted_insertion__stays_short) {
        counted_checker checker;
        for (int i = 0; i < 1'000; ++i) {
            checker.keys.insert(checker.keys.end(), i);
            checker.keys.emplace_hint(checker.keys.begin(), -i);
            checker.expect_short();
        }
    }

    TEST_F(shape_tests, erasing__stays_short) {
        // Erase from one side, so that the other becomes too tall.
        counted_checker front;
        counted_checker back;
        counted_checker random;
        front.keys.insert_range(shuffled(1'000));
        back.keys.insert_range(shuffled(1'000));
        random.keys.insert_range(shuffled(1'000));
        for (const int value : shuffled(1'000)) {
            front.keys.erase(front.keys.begin());
            std::ignore = back.keys.extract(std::prev(back.keys.end()));
            random.keys.erase(value);
            front.expect_short();
            back.expect_short();
            random.expect_short();
        }
        EXPECT_TRUE(random.keys.empty());
    }

    TEST_F(shape_tests, merge__keeps_both_short) {
        counted_checker checker;
        counted_checker source;
        checker.keys.insert_range(std::views::iota(500, 700));
        source.keys.insert_range(std::views::iota(0, 1'000));

        checker.keys.merge(source.keys);

        EXPECT_EQ(checker.keys.size(), 1'000u);
        EXPECT_EQ(source.keys.size(), 200u);
        checker.expect_short();
        source.expect_short();
    }

    TEST_F(shape_tests, copy__keeps_balancing) {
        // A copy has the same shape, and must know its colors to stay short.
        counted_checker checker;
        checker.keys.insert_range(shuffled(500));
        const counted_set original = checker.keys;
        checker.keys = original;
        checker.expect_short();

        for (int i = 500; i < 1'000; ++i) {
            checker.keys.insert(i);
            checker.expect_short();
        }
        for (int i = 0; i < 900; ++i) {
            checker.keys.erase(i);
            checker.expect_short();
        }
    }

    TEST_F(shape_tests, large_set) {
        constexpr int size = 1'000'000;
        const int_set keys(
            std::from_range,
            std::views::iota(0, size)
        );
        int_set copy = keys;

        EXPECT_TRUE(copy == keys);
        EXPECT_EQ(*keys.find(size - 1), size - 1);
        EXPECT_EQ(
            containers::erase_if(copy, [](const int i) { return i % 2 == 0; }),
            500'000u
        );

        copy.clear();

        expect_holds(copy, {});
    }

    // ── Allocator Tests ─────────────────────────────────────────────────────
    TEST_F(allocator_tests, copy_constructor__selects_allocator) {
        struct allocation_stats stats;
        const fixed_set keys({1, 2}, fixed(&stats, 1));

        const fixed_set copy = keys;
        const fixed_set with_allocator(keys, fixed(&stats, 5));

        EXPECT_EQ(copy.get_allocator().id, 101);
        EXPECT_EQ(with_allocator.get_allocator().id, 5);
        expect_holds(with_allocator, {1, 2});
    }

    TEST_F(allocator_tests, move_constructor__equal_and_unequal) {
        struct allocation_stats stats;
        fixed_set keys({2, 1}, fixed(&stats, 1));
        const auto it = keys.begin();

        fixed_set equal(std::move(keys), fixed(&stats, 1));

        EXPECT_EQ(equal.begin(), it);
        expect_holds(keys, {});

        const fixed_set unequal(std::move(equal), fixed(&stats, 2));

        EXPECT_NE(unequal.begin(), it);
        expect_holds(unequal, {1, 2});
        expect_holds(equal, {});
    }

    TEST_F(allocator_tests, assignment__propagates) {
        struct allocation_stats stats;

        {
            propagating_set src_set({1, 2}, propagating(&stats, 1));
            propagating_set dst_set({7, 8, 9}, propagating(&stats, 2));

            dst_set = src_set;

            EXPECT_EQ(dst_set.get_allocator().id, 1);
            expect_holds(dst_set, {1, 2});

            propagating_set moved_to({9}, propagating(&stats, 3));
            const auto it = src_set.begin();
            moved_to = std::move(src_set);

            EXPECT_EQ(moved_to.get_allocator().id, 1);
            EXPECT_EQ(moved_to.begin(), it);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, assignment__keeps_allocator) {
        struct allocation_stats stats;

        {
            fixed_set src_set({1, 2}, fixed(&stats, 1));
            fixed_set equal({9}, fixed(&stats, 1));
            fixed_set unequal({9}, fixed(&stats, 2));
            const auto it = src_set.begin();

            unequal = src_set;

            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {1, 2});

            equal = std::move(src_set);

            EXPECT_EQ(equal.begin(), it);

            unequal = std::move(equal);

            EXPECT_NE(unequal.begin(), it);
            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {1, 2});
            expect_holds(equal, {});
            static_assert(!std::is_nothrow_move_assignable_v<fixed_set>);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        propagating_set lhs({1}, propagating(&stats, 1));
        propagating_set rhs({2}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        expect_holds(lhs, {2});
    }

    TEST_F(allocator_tests, polymorphic__reaches_elements) {
        std::pmr::monotonic_buffer_resource resource;
        containers::pmr::set<std::pmr::string> keys(&resource);

        keys.emplace("a string too long for the small buffer");
        keys.insert("b");
        keys.insert(keys.end(), "c");

        for (const std::pmr::string& element : keys) {
            EXPECT_EQ(element.get_allocator().resource(), &resource);
        }

        // `polymorphic_allocator` can't be assigned, which copying mustn't
        // need.
        containers::pmr::set<std::pmr::string> copy;
        copy = keys;

        EXPECT_EQ(copy, keys);
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            fixed_set keys(fixed(&stats, 1));
            keys.insert_range(shuffled(100));
            keys.emplace(5);
            keys.emplace_hint(keys.begin(), 500);
            keys.erase(keys.begin());
            keys.erase(keys.find(10), keys.find(20));
            std::ignore = keys.extract(50);
            keys.insert(keys.extract(51));
            fixed_set other({1000, 60}, fixed(&stats, 1));
            keys.merge(other);
            fixed_set copy(keys, fixed(&stats, 3));
            copy = keys;
            copy = {1, 2, 3};
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    TEST_F(allocator_tests, insert__duplicate_allocates_nothing) {
        struct allocation_stats stats;
        fixed_set keys({1, 2}, fixed(&stats, 1));
        const std::vector<int> values{1, 2};

        keys.insert(1);
        keys.insert(keys.begin(), 2);
        keys.insert_range(values);

        EXPECT_EQ(stats.allocations, 2);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, inserting__leaves_set_unchanged) {
        throwing::countdown = -1;
        set<struct throwing> keys{2, 1};
        const struct throwing value(5);
        const int live = throwing::live;

        const auto expect_unchanged = [&](auto&& insert) {
            throwing::countdown = 1;
            EXPECT_THROW(insert(), std::runtime_error);
            throwing::countdown = -1;
            EXPECT_THAT(keys, ElementsAre(1, 2));
            EXPECT_EQ(throwing::live, live);
        };

        expect_unchanged([&] { keys.insert(value); });
        expect_unchanged([&] { keys.insert(keys.end(), value); });
        expect_unchanged([&] { keys.emplace(value); });
        expect_unchanged([&] { keys.emplace_hint(keys.begin(), value); });
    }

    TEST_F(exception_tests, copying__leaks_nothing) {
        throwing::countdown = -1;
        const set<struct throwing> keys{4, 2, 6, 1, 3, 5, 7};
        set<struct throwing> other{8, 9};
        const int live = throwing::live;

        for (int fail_at = 1; fail_at <= 7; ++fail_at) {
            throwing::countdown = fail_at;
            EXPECT_THROW(auto copy = keys, std::runtime_error);

            throwing::countdown = fail_at;
            EXPECT_THROW(other = keys, std::runtime_error);

            throwing::countdown = -1;
            EXPECT_EQ(throwing::live, live);
            EXPECT_THAT(other, ElementsAre(8, 9));
        }
    }

    TEST_F(exception_tests, moving_elements__leaves_source_valid) {
        using throwing_set = set<
            struct throwing,
            std::less<struct throwing>,
            struct test_allocator<struct throwing, false>
        >;

        throwing::countdown = -1;
        struct allocation_stats stats;
        const int live = throwing::live;
        throwing_set src_set({2, 1, 3}, {&stats, 1});

        throwing::countdown = 2;

        EXPECT_THROW(
            throwing_set(
                std::move(src_set),
                test_allocator<struct throwing, false>(&stats, 2)
            ),
            std::runtime_error
        );
        throwing::countdown = -1;
        EXPECT_TRUE(src_set.empty());
        EXPECT_EQ(throwing::live, live);
        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(exception_tests, comparator__throws) {
        for (int fail_at = 1; fail_at <= 3; ++fail_at) {
            int calls = 0;
            int countdown = -1;
            struct allocation_stats stats;
            using set_type =
                set<int, struct counting_less, fixed>;

            {
                set_type keys(
                    {4, 2, 6},
                    counting_less{&calls, &countdown},
                    fixed(&stats, 1)
                );
                set_type source(
                    {1, 3, 5},
                    counting_less{&calls},
                    fixed(&stats, 1)
                );

                countdown = fail_at;
                EXPECT_THROW(keys.insert(3), std::runtime_error);
                countdown = fail_at;
                EXPECT_THROW(keys.emplace(3), std::runtime_error);
                countdown = -1;
                expect_holds(keys, {2, 4, 6});

                // Every element stays in one set or the other.
                countdown = fail_at;
                EXPECT_THROW(keys.merge(source), std::runtime_error);
                countdown = -1;
                EXPECT_EQ(keys.size() + source.size(), 6u);
                EXPECT_TRUE(std::ranges::is_sorted(keys));
                EXPECT_TRUE(std::ranges::is_sorted(source));
            }

            EXPECT_EQ(stats.live, 0);
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, builds_at_compile_time) {
        static_assert([] {
            int_set keys{5, 3, 8, 4};
            keys.insert(1);
            keys.emplace(9);
            keys.erase(5);
            int_set copy = keys;
            copy.insert_range(std::views::iota(0, 3));
            copy.erase(copy.find(3), copy.find(9));
            return keys == int_set{1, 3, 4, 8, 9} &&
                copy == int_set{0, 1, 2, 9} &&
                copy < keys &&
                keys.contains(4) &&
                *keys.lower_bound(5) == 8 &&
                *keys.rbegin() == 9;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, moves_nodes_at_compile_time) {
        static_assert([] {
            int_set keys{2, 4};
            descending source{1, 2, 3};
            keys.merge(source);
            auto node = keys.extract(4);
            node.value() = 0;
            keys.insert(std::move(node));
            int_set other = std::move(keys);
            swap(keys, other);
            return keys == int_set{0, 1, 2, 3} &&
                source.size() == 1 &&
                other.empty();
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, nested_sets_at_compile_time) {
        // A constant expression can't leak or read freed memory, so this also
        // checks that erasing by reference to an element is safe.
        static_assert([] {
            set<int_set> keys{{1}, {2, 3}, {}};
            keys.insert(*keys.begin());
            keys.erase(*keys.begin());
            return keys == set<int_set>{{2, 3}, {1}};
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_if__removes_matching) {
        int_set keys(std::from_range, shuffled(10));

        EXPECT_EQ(
            containers::erase_if(keys, [](const int x) { return x % 2 == 0; }),
            5u
        );
        expect_holds(keys, {1, 3, 5, 7, 9});
    }

    TEST_F(function_tests, interface__matches_std) {
        // Runs the same calls on both containers, so this fails to compile,
        // or gives different results, wherever the two interfaces differ.
        const auto exercise = [](auto keys) {
            std::vector<long> log;
            const auto note = [&](const auto value) {
                log.push_back(static_cast<long>(value));
            };

            std::mt19937 random(1);
            for (int step = 0; step < 5000; ++step) {
                const int value = static_cast<int>(random() % 60);
                const auto length = std::ssize(keys);
                const auto offset =
                    static_cast<std::ptrdiff_t>(random()) % (length + 1);
                const auto position = std::next(keys.begin(), offset);

                auto other = keys;
                switch (random() % 12) {
                case 0:
                case 1: note(keys.insert(value).second); break;
                case 2: note(keys.emplace(value).second); break;
                case 3: note(*keys.insert(position, value)); break;
                case 4: note(*keys.emplace_hint(position, value)); break;
                case 5: keys.insert({value, value + 7, value - 3}); break;
                case 6: note(keys.erase(value)); break;
                case 7:
                    if (offset != length) {
                        note(keys.erase(position) == keys.end());
                    }
                    break;
                case 8:
                    if (length > 30) {
                        keys.erase(position, keys.end());
                    }
                    break;
                case 9:
                    if (auto node = keys.extract(value)) {
                        node.value() += 1;
                        const auto result = keys.insert(std::move(node));
                        note(result.inserted);
                        note(*result.position);
                    }
                    break;
                case 10:
                    other.erase(other.begin(), other.lower_bound(value));
                    other.insert({value + 1, value + 2});
                    keys.merge(other);
                    note(other.size());
                    break;
                case 11:
                    other.insert(value);
                    keys.swap(other);
                    note(keys == other);
                    note(keys < other);
                    break;
                }

                note(keys.size());
                for (const int element : keys | std::views::reverse) {
                    note(element);
                }
                for (const int element : keys) {
                    note(element);
                }
                note(-1000);
            }
            return log;
        };

        // Not `EXPECT_EQ`, which takes minutes to print logs this long.
        EXPECT_TRUE(exercise(int_set{1, 2}) == exercise(std::set{1, 2}));
    }
} // namespace containers::set_testing
