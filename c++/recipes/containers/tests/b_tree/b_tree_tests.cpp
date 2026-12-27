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
#include <new>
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
#include <containers/b_tree.hpp>

namespace containers::b_tree_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::b_tree;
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

        // Runs with nodes that hold many elements, and with ones that hold as
        // few as they ever do.
        template<typename Key>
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

            // Nodes allocated and not yet freed.
            std::ptrdiff_t live = 0;

            // The allocation that takes this to 0 throws. -1 never does.
            int countdown = -1;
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
                if (
                    this->stats->countdown > 0 &&
                    --this->stats->countdown == 0
                ) {
                    throw std::bad_alloc();
                }
                ++this->stats->allocations;
                this->stats->live += static_cast<std::ptrdiff_t>(n);
                return std::allocator<T>().allocate(n);
            }

            void deallocate(T* const ptr, const std::size_t n) noexcept {
                ++this->stats->deallocations;
                this->stats->live -= static_cast<std::ptrdiff_t>(n);
                std::allocator<T>().deallocate(ptr, n);
            }

            // A copied tree gets an allocator with an id 100 higher, so
            // tests can see this was called.
            [[nodiscard]]
            auto select_on_container_copy_construction() const
                -> struct test_allocator {
                return test_allocator(this->stats, this->id + 100);
            }
        };

        // ── `struct throwing` Definition ────────────────────────────────────
        // Copies count down `countdown`, and the one that reaches 0 throws.
        // `live` counts objects not yet destroyed.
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

            throwing(struct throwing&& other) noexcept
                : value(std::exchange(other.value, 0)) {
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

        // ── `struct wide` Definition ────────────────────────────────────────
        // So large that nodes hold as few of them as they ever do, which
        // makes a tall tree out of few elements.
        struct wide {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            std::byte padding[252]{};

            // ── Constructors ────────────────────────────────────────────────
            constexpr wide(const int value) noexcept : value(value) {}

            // ── Operators ───────────────────────────────────────────────────
            // Compares as an int too.
            [[nodiscard]]
            constexpr operator int() const noexcept { return this->value; }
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
        using int_tree = b_tree<int>;

        using string_tree = b_tree<std::string>;

        using descending = b_tree<int, std::greater<int>>;

        using dynamic_order =
            b_tree<int, std::function<bool(int, int)>>;

        using text_tree = b_tree<struct text, struct text_less>;

        using counted_tree = b_tree<int, struct counting_less>;

        using propagating = struct test_allocator<int, true>;

        using fixed = struct test_allocator<int, false>;

        using propagating_tree =
            b_tree<int, std::less<int>, propagating>;

        using fixed_tree = b_tree<int, std::less<int>, fixed>;

        // ── `struct counted_checker` Definition ─────────────────────────────
        // A tree that can tell if its nodes are full enough, from how many
        // there are, and if it is short enough, from how many comparisons it
        // takes to look up its elements.
        template<typename Key>
        struct counted_checker {
            // ── Type Aliases ────────────────────────────────────────────────
            using node = detail::b_tree::node<Key>;

            using tree_type = b_tree<
                Key,
                struct counting_less,
                struct test_allocator<Key, false>
            >;

            // ── Fields ──────────────────────────────────────────────────────
            struct allocation_stats stats;

            int calls = 0;

            tree_type tree{counting_less{&calls}, {&stats, 1}};

            // ── Constructors ────────────────────────────────────────────────
            counted_checker() = default;

            // The tree points to `calls`, so this must stay in place.
            counted_checker(const struct counted_checker&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct counted_checker&
            ) -> struct counted_checker& = delete;

            // ── Methods ─────────────────────────────────────────────────────
            // Expects the tree to have no more nodes and levels than one of
            // its size can.
            void expect_balanced() {
                const std::size_t size = this->tree.size();
                constexpr std::size_t least_count = node::least_count;

                // The root may hold as little as one element.
                const std::size_t most_nodes =
                    size == 0 ? 0 : (size - 1) / least_count + 1;
                ASSERT_LE(
                    this->stats.live,
                    static_cast<std::ptrdiff_t>(most_nodes)
                );

                // One to see that an element is equal, and a binary search
                // of a node at each level. `least_size` is the least that a
                // tree with one more level can hold.
                int most_calls = 1;
                std::size_t least_size = 1;
                std::size_t children = least_count + 1;
                while (least_size <= size) {
                    most_calls += std::bit_width(node::capacity);
                    least_size = 2 * children - 1;
                    children *= least_count + 1;
                }

                for (const int key : {0, 1, 499, 500, 998, 999}) {
                    this->calls = 0;
                    std::ignore = this->tree.contains(key);
                    ASSERT_LE(this->calls, most_calls);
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

        // Expects `tree` to hold `values`, whichever way it is read.
        void expect_holds(const auto& tree, const std::vector<int>& values) {
            EXPECT_EQ(tree.size(), values.size());
            EXPECT_EQ(tree.empty(), values.empty());
            EXPECT_TRUE(std::ranges::equal(tree, values));
            EXPECT_TRUE(
                std::ranges::equal(
                    tree | std::views::reverse,
                    values | std::views::reverse
                )
            );
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<int_tree::key_type, int>);
        static_assert(std::is_same_v<int_tree::value_type, int>);
        static_assert(std::is_same_v<int_tree::key_compare, std::less<int>>);
        static_assert(std::is_same_v<int_tree::value_compare, std::less<int>>);
        static_assert(
            std::is_same_v<int_tree::allocator_type, std::allocator<int>>
        );
        static_assert(std::is_same_v<int_tree::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_tree::difference_type, std::ptrdiff_t>
        );
        static_assert(std::is_same_v<int_tree::reference, int&>);
        static_assert(std::is_same_v<int_tree::const_reference, const int&>);
        static_assert(std::is_same_v<int_tree::pointer, int*>);
        static_assert(std::is_same_v<int_tree::const_pointer, const int*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, ranges_and_iterators) {
        static_assert(std::ranges::bidirectional_range<int_tree>);
        static_assert(std::ranges::sized_range<const int_tree>);
        static_assert(std::ranges::common_range<const int_tree>);
        static_assert(std::is_trivially_copyable_v<int_tree::iterator>);
        static_assert(
            std::is_same_v<
                int_tree::reverse_iterator,
                std::reverse_iterator<int_tree::iterator>
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pmr_alias) {
        static_assert(
            std::is_same_v<
                containers::pmr::b_tree<int>,
                b_tree<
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
        const int_tree tree;

        expect_holds(tree, {});
        static_assert(std::is_nothrow_default_constructible_v<int_tree>);
    }

    TEST_F(constructor_tests, comparator_and_allocator_constructors) {
        struct allocation_stats stats;
        dynamic_order tree{std::function<bool(int, int)>(std::greater<>())};
        const fixed_tree with_allocator(fixed(&stats, 7));

        tree.insert({1, 3, 2});

        expect_holds(tree, {3, 2, 1});
        EXPECT_EQ(with_allocator.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 0);
        static_assert(!std::is_convertible_v<std::less<int>, int_tree>);
        static_assert(!std::is_convertible_v<std::allocator<int>, int_tree>);
    }

    TEST_F(constructor_tests, iterator_constructor) {
        const std::vector<int> values{3, 1, 3, 2};
        std::istringstream input("6 4 5 4");
        struct allocation_stats stats;

        expect_holds(int_tree(values.begin(), values.end()), {1, 2, 3});
        expect_holds(
            int_tree(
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
            fixed_tree(values.begin(), values.end(), fixed(&stats, 1)),
            {1, 2, 3}
        );
    }

    TEST_F(constructor_tests, from_range_constructor) {
        const std::vector<int> values{3, 1, 3, 2};
        std::istringstream input("6 4 5");
        struct allocation_stats stats;

        expect_holds(int_tree(std::from_range, values), {1, 2, 3});
        expect_holds(
            int_tree(std::from_range, std::views::istream<int>(input)),
            {4, 5, 6}
        );
        expect_holds(
            descending(std::from_range, values, std::greater<int>()),
            {3, 2, 1}
        );
        expect_holds(
            fixed_tree(std::from_range, values, fixed(&stats, 1)),
            {1, 2, 3}
        );
    }

    TEST_F(constructor_tests, initializer_list_constructor) {
        struct allocation_stats stats;

        expect_holds(int_tree{2, 3, 1, 2}, {1, 2, 3});
        expect_holds(fixed_tree({2, 1}, fixed(&stats, 1)), {1, 2});
    }

    TEST_F(constructor_tests, copy_constructor) {
        const std::vector<int> values = shuffled(200);
        const int_tree src_tree(std::from_range, values);
        int_tree dst_tree = src_tree;

        EXPECT_EQ(dst_tree, src_tree);

        dst_tree.erase(5);

        EXPECT_TRUE(src_tree.contains(5));
        EXPECT_EQ(dst_tree.size(), 199u);
        expect_holds(int_tree(int_tree()), {});
    }

    TEST_F(constructor_tests, move_constructor__keeps_iterators) {
        int_tree src_tree{2, 1, 3};
        const auto it = src_tree.begin();
        const int_tree dst_tree = std::move(src_tree);

        EXPECT_EQ(dst_tree.begin(), it);
        expect_holds(dst_tree, {1, 2, 3});
        expect_holds(src_tree, {});
        static_assert(std::is_nothrow_move_constructible_v<int_tree>);

        src_tree.insert({5, 4});

        expect_holds(src_tree, {4, 5});
    }

    TEST_F(constructor_tests, move_constructor__leaves_comparator) {
        dynamic_order src_tree({1, 2}, std::greater<>());
        const dynamic_order dst_tree = std::move(src_tree);

        src_tree.insert({3, 4});

        expect_holds(dst_tree, {2, 1});
        expect_holds(src_tree, {4, 3});
    }

    TEST_F(constructor_tests, deduction_guides) {
        const std::vector<int> values{1, 2};
        const std::greater<int> comp;
        const std::pmr::polymorphic_allocator<int> alloc;
        using pmr_tree = containers::pmr::b_tree<int>;
        using pmr_descending =
            containers::pmr::b_tree<int, std::greater<int>>;

        const b_tree a(values.begin(), values.end());
        const b_tree b(values.begin(), values.end(), comp);
        const b_tree c(values.begin(), values.end(), alloc);
        const b_tree d(values.begin(), values.end(), comp, alloc);
        const b_tree e(std::from_range, values);
        const b_tree f(std::from_range, values, comp);
        const b_tree g(std::from_range, values, alloc);
        const b_tree h(std::from_range, values, comp, alloc);
        const b_tree i{1, 2};
        const b_tree j({1, 2}, comp);
        const b_tree k({1, 2}, alloc);
        const b_tree l({1, 2}, comp, alloc);

        static_assert(std::is_same_v<decltype(a), const int_tree>);
        static_assert(std::is_same_v<decltype(b), const descending>);
        static_assert(std::is_same_v<decltype(c), const pmr_tree>);
        static_assert(std::is_same_v<decltype(d), const pmr_descending>);
        static_assert(std::is_same_v<decltype(e), const int_tree>);
        static_assert(std::is_same_v<decltype(f), const descending>);
        static_assert(std::is_same_v<decltype(g), const pmr_tree>);
        static_assert(std::is_same_v<decltype(h), const pmr_descending>);
        static_assert(std::is_same_v<decltype(i), const int_tree>);
        static_assert(std::is_same_v<decltype(j), const descending>);
        static_assert(std::is_same_v<decltype(k), const pmr_tree>);
        static_assert(std::is_same_v<decltype(l), const pmr_descending>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto first = std::make_shared<int>(1);
        const auto second = std::make_shared<int>(2);

        {
            const b_tree<std::shared_ptr<int>> tree{first, second};

            EXPECT_EQ(first.use_count(), 2);
        }

        EXPECT_EQ(first.use_count(), 1);
        EXPECT_EQ(second.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment) {
        const dynamic_order src_tree({1, 2, 3}, std::greater<>());
        dynamic_order dst_tree({7, 8}, std::less<>());

        dst_tree = src_tree;
        dst_tree.insert(4);

        expect_holds(dst_tree, {4, 3, 2, 1});
        expect_holds(src_tree, {3, 2, 1});

        const auto& self = dst_tree;
        dst_tree = self;

        expect_holds(dst_tree, {4, 3, 2, 1});
    }

    TEST_F(operator_tests, move_assignment__keeps_iterators) {
        int_tree src_tree{2, 1, 3};
        int_tree dst_tree{9};
        const auto it = src_tree.begin();

        dst_tree = std::move(src_tree);

        EXPECT_EQ(dst_tree.begin(), it);
        expect_holds(dst_tree, {1, 2, 3});
        expect_holds(src_tree, {});
        static_assert(std::is_nothrow_move_assignable_v<int_tree>);

        auto& self = dst_tree;
        dst_tree = std::move(self);

        expect_holds(dst_tree, {1, 2, 3});
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_tree tree{1, 2};

        tree = {5, 4, 5};

        expect_holds(tree, {4, 5});
    }

    TEST_F(operator_tests, equality__ignores_shape) {
        EXPECT_EQ((int_tree{1, 2, 3}), (int_tree{2, 3, 1}));
        EXPECT_NE((int_tree{1, 2}), (int_tree{1, 2, 3}));
        EXPECT_NE((int_tree{1, 2}), (int_tree{1, 3}));
        static_assert(
            !std::equality_comparable<b_tree<struct less_only>>
        );
    }

    TEST_F(operator_tests, three_way__is_lexicographical) {
        EXPECT_LT((int_tree{1, 2}), (int_tree{1, 3}));
        EXPECT_LT((int_tree{1, 2}), (int_tree{1, 2, 3}));
        EXPECT_GT((int_tree{2}), (int_tree{1, 9}));

        const b_tree<struct less_only> lhs{{1}, {2}};
        const b_tree<struct less_only> rhs{{1}, {3}};

        EXPECT_TRUE(lhs < rhs);
        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        static_assert(
            std::is_same_v<
                decltype(int_tree() <=> int_tree()),
                std::strong_ordering
            >
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, observers) {
        const descending tree{1, 2};

        EXPECT_TRUE(tree.key_comp()(2, 1));
        EXPECT_TRUE(tree.value_comp()(2, 1));
        EXPECT_GT(tree.max_size(), 1'000'000u);
        EXPECT_EQ(tree.cbegin(), tree.begin());
        EXPECT_EQ(tree.cend(), tree.end());
        EXPECT_EQ(*tree.rbegin(), 1);
        EXPECT_EQ(*tree.crbegin(), 1);
        EXPECT_EQ(std::distance(tree.rbegin(), tree.rend()), 2);
        EXPECT_EQ(tree.crend(), tree.rend());
    }

    TEST_F(method_tests, insert__reports_whether_inserted) {
        string_tree tree;
        const std::string value = "b";

        const auto [first, first_inserted] = tree.insert(value);
        const auto [second, second_inserted] = tree.insert("b");
        const auto [third, third_inserted] = tree.insert(std::string("a"));

        EXPECT_TRUE(first_inserted);
        EXPECT_FALSE(second_inserted);
        EXPECT_EQ(second, first);
        EXPECT_TRUE(third_inserted);
        EXPECT_EQ(third, tree.begin());
        EXPECT_THAT(tree, ElementsAre("a", "b"));
    }

    TEST_F(method_tests, insert__duplicate_keeps_argument) {
        b_tree<std::string> tree{"a long enough string to move"};
        std::string value = "a long enough string to move";

        tree.insert(std::move(value));
        tree.insert(tree.begin(), std::move(value));

        EXPECT_EQ(value, "a long enough string to move");
    }

    TEST_F(method_tests, insert__hint_never_changes_result) {
        for (int hint = 0; hint <= 5; ++hint) {
            for (int value = 0; value <= 10; ++value) {
                int_tree tree{5, 1, 7, 3, 9};
                std::set<int> expected{1, 3, 5, 7, 9};
                expected.insert(value);

                const auto it = tree.insert(
                    std::next(tree.begin(), hint),
                    value
                );

                EXPECT_EQ(*it, value);
                expect_holds(tree, {expected.begin(), expected.end()});
            }
        }
    }

    TEST_F(method_tests, insert__good_hint_is_fast) {
        int calls = 0;
        counted_tree tree(counting_less{&calls});

        // Every key goes at the end, which the hint says.
        for (int i = 0; i < 1000; ++i) {
            tree.insert(tree.end(), i);
        }

        EXPECT_LE(calls, 1000);

        calls = 0;
        const std::vector<int> sorted(tree.begin(), tree.end());
        const counted_tree copy(
            std::from_range,
            sorted,
            counting_less{&calls}
        );

        EXPECT_LE(calls, 1000);
    }

    TEST_F(method_tests, insert__ranges) {
        int_tree tree{5};
        const std::vector<int> values{3, 5, 1};

        tree.insert(values.begin(), values.end());
        tree.insert({4, 4, 9});
        tree.insert_range(std::views::iota(0, 3));

        expect_holds(tree, {0, 1, 2, 3, 4, 5, 9});

        // Elements made from another type.
        string_tree strings;
        const std::vector<const char*> literals{"b", "a", "b"};
        strings.insert_range(literals);

        EXPECT_THAT(strings, ElementsAre("a", "b"));
    }

    TEST_F(method_tests, insert__moves_from_range) {
        std::vector<std::unique_ptr<int>> values;
        values.push_back(std::make_unique<int>(1));
        const int* const element = values.front().get();

        const b_tree<std::unique_ptr<int>> tree(
            std::from_range,
            values | std::views::as_rvalue
        );

        EXPECT_EQ(tree.begin()->get(), element);
    }

    TEST_F(method_tests, emplace) {
        string_tree tree;

        const auto [it, inserted] = tree.emplace(3, 'x');

        EXPECT_EQ(*it, "xxx");
        EXPECT_TRUE(inserted);
        EXPECT_FALSE(tree.emplace("xxx").second);
        EXPECT_EQ(*tree.emplace_hint(tree.begin(), "a"), "a");
        EXPECT_EQ(tree.emplace_hint(tree.end(), "a"), tree.begin());
        EXPECT_THAT(tree, ElementsAre("a", "xxx"));
    }

    TEST_F(method_tests, move_only_elements) {
        // Nothing here may need to copy an element.
        b_tree<std::unique_ptr<int>> tree;
        for (int i = 0; i < 500; ++i) {
            tree.insert(std::make_unique<int>(i));
        }
        tree.emplace_hint(tree.end(), std::make_unique<int>(500));
        tree.erase(tree.begin());
        tree.insert(tree.extract(tree.begin()));

        auto moved = std::move(tree);
        tree = std::move(moved);
        swap(tree, moved);
        tree.merge(moved);
        const b_tree<std::unique_ptr<int>> with_allocator(
            std::move(tree),
            std::allocator<std::unique_ptr<int>>()
        );

        EXPECT_EQ(with_allocator.size(), 500u);
        EXPECT_TRUE(std::ranges::is_sorted(with_allocator));
    }

    TEST_F(method_tests, insert__part_of_an_element) {
        // Each key refers to an element that inserting it moves.
        b_tree<std::string, std::less<>> tree;
        for (char c = 'b'; c <= 'z'; ++c) {
            tree.insert(std::string(1, c) + " and a long enough suffix");
        }

        const std::size_t old_size = tree.size();
        for (int i = 0; i < 25; ++i) {
            const std::string_view last = *tree.rbegin();
            tree.insert(last.substr(0, last.size() - 1));
            tree.erase(std::prev(tree.end()));
        }

        EXPECT_EQ(tree.size(), old_size);
        EXPECT_EQ(*tree.rbegin(), "z");
    }

    TEST_F(method_tests, erase__every_position) {
        // Between them, these borrow from and merge with the nodes on either
        // side, at every level.
        using wide_tree = b_tree<struct wide>;
        const std::vector<int> values = shuffled(150);
        for (int erased = 0; erased < 150; ++erased) {
            wide_tree tree(std::from_range, values);
            std::set<int> expected(values.begin(), values.end());

            // Go on from there to the end, and then back to the start.
            auto it = tree.find(erased);
            while (it != tree.end()) {
                expected.erase(*it);
                it = tree.erase(it);
            }
            while (!tree.empty()) {
                expected.erase(*tree.rbegin());
                it = tree.erase(std::prev(tree.end()));
                EXPECT_EQ(it, tree.end());
                EXPECT_TRUE(
                    std::ranges::equal(tree, expected, std::equal_to<>())
                );
            }
        }
    }

    TEST_F(method_tests, erase__returns_next) {
        // Erase every third element in one pass.
        const auto exercise = [](auto tree) {
            for (int i = 0; i < 1'000; ++i) {
                tree.insert(i);
            }

            int expected = 0;
            auto it = tree.begin();
            while (it != tree.end()) {
                EXPECT_EQ(*it, expected);
                if (expected % 3 == 0) {
                    it = tree.erase(it);
                } else {
                    ++it;
                }
                ++expected;
            }

            EXPECT_EQ(expected, 1'000);
            EXPECT_EQ(tree.size(), 666u);
            for (int i = 0; i < 1'000; ++i) {
                EXPECT_EQ(tree.contains(i), i % 3 != 0);
            }
        };

        exercise(int_tree());
        exercise(b_tree<struct wide>());
    }

    TEST_F(method_tests, erase__range_and_key) {
        int_tree tree{4, 2, 6, 1, 3, 5, 7};

        auto it = tree.erase(tree.find(2), tree.find(5));

        EXPECT_EQ(*it, 5);
        expect_holds(tree, {1, 5, 6, 7});
        EXPECT_EQ(tree.erase(4), 0u);
        EXPECT_EQ(tree.erase(5), 1u);

        // The key may be the element itself.
        EXPECT_EQ(tree.erase(*tree.begin()), 1u);
        expect_holds(tree, {6, 7});

        it = tree.erase(tree.begin(), tree.begin());

        EXPECT_EQ(it, tree.begin());

        it = tree.erase(tree.begin(), tree.end());

        EXPECT_EQ(it, tree.end());
        expect_holds(tree, {});
    }

    TEST_F(method_tests, clear) {
        int_tree tree(std::from_range, shuffled(100));

        tree.clear();
        tree.clear();

        expect_holds(tree, {});

        tree.insert(1);

        expect_holds(tree, {1});
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        dynamic_order lhs({1, 2}, std::less<>());
        dynamic_order rhs({3, 4, 5}, std::greater<>());
        const auto it = lhs.begin();

        lhs.swap(rhs);

        EXPECT_EQ(it, rhs.begin());
        EXPECT_EQ(*it, 1);

        lhs.insert(6);
        rhs.insert(0);

        expect_holds(lhs, {6, 5, 4, 3});
        expect_holds(rhs, {0, 1, 2});

        dynamic_order empty;
        empty.swap(rhs);

        expect_holds(rhs, {});
        expect_holds(empty, {0, 1, 2});

        empty.swap(empty);

        expect_holds(empty, {0, 1, 2});
        static_assert(std::is_nothrow_swappable_v<int_tree>);
    }

    // ── Lookup Tests ────────────────────────────────────────────────────────
    TEST_F(lookup_tests, matches_set) {
        int_tree tree;
        std::set<int> expected;
        for (const int value : shuffled(50)) {
            tree.insert(value * 2);
            expected.insert(value * 2);
        }

        const auto offset = [&](const auto it) {
            return std::distance(tree.begin(), it);
        };
        const auto expected_offset = [&](const auto it) {
            return std::distance(expected.begin(), it);
        };

        for (int key = -1; key <= 100; ++key) {
            EXPECT_EQ(offset(tree.find(key)),
                      expected_offset(expected.find(key)));
            EXPECT_EQ(offset(tree.lower_bound(key)),
                      expected_offset(expected.lower_bound(key)));
            EXPECT_EQ(offset(tree.upper_bound(key)),
                      expected_offset(expected.upper_bound(key)));
            EXPECT_EQ(tree.count(key), expected.count(key));
            EXPECT_EQ(tree.contains(key), expected.contains(key));

            const auto [first, last] = tree.equal_range(key);
            EXPECT_EQ(first, tree.lower_bound(key));
            EXPECT_EQ(last, tree.upper_bound(key));
        }
    }

    TEST_F(lookup_tests, empty_tree) {
        const int_tree tree;

        EXPECT_EQ(tree.find(1), tree.end());
        EXPECT_EQ(tree.lower_bound(1), tree.end());
        EXPECT_EQ(tree.upper_bound(1), tree.end());
        EXPECT_FALSE(tree.contains(1));
        EXPECT_EQ(tree.count(1), 0u);
    }

    TEST_F(lookup_tests, transparent__makes_no_key) {
        text_tree tree;
        tree.emplace("a");
        tree.emplace("b");
        text::made = 0;

        const std::string_view key = "b";
        const text_tree& view = tree;

        EXPECT_EQ(view.find(key), std::next(view.begin()));
        EXPECT_TRUE(view.contains(key));
        EXPECT_EQ(view.count(key), 1u);
        EXPECT_EQ(view.lower_bound(key), view.find(key));
        EXPECT_EQ(view.upper_bound(key), view.end());
        EXPECT_EQ(view.equal_range(key).second, view.end());
        EXPECT_FALSE(tree.insert(key).second);
        EXPECT_EQ(tree.insert(tree.begin(), key), tree.find(key));
        EXPECT_EQ(tree.erase(key), 1u);
        EXPECT_FALSE(tree.extract(key));
        EXPECT_EQ(text::made, 0);

        // Inserting makes the one element it needs.
        EXPECT_TRUE(tree.insert(key).second);
        const auto it = tree.insert(tree.end(), std::string_view("c"));
        EXPECT_EQ(it, std::prev(tree.end()));
        EXPECT_EQ(text::made, 2);
    }

    TEST_F(lookup_tests, transparent__many_equivalent) {
        b_tree<int, struct tens_less> tree;
        for (const int value : shuffled(50)) {
            tree.insert(value);
        }

        EXPECT_EQ(tree.count(tens{2}), 10u);
        EXPECT_EQ(*tree.find(tens{2}), 20);
        EXPECT_EQ(*tree.lower_bound(tens{2}), 20);
        EXPECT_EQ(*tree.upper_bound(tens{2}), 30);
        EXPECT_EQ(tree.erase(tens{2}), 10u);
        EXPECT_EQ(tree.erase(tens{9}), 0u);
        EXPECT_EQ(tree.size(), 40u);
        EXPECT_FALSE(tree.contains(tens{2}));
        EXPECT_EQ(tree.extract(tens{3}).value(), 30);
    }

    TEST_F(lookup_tests, transparent__iterators_stay_iterators) {
        b_tree<int, std::less<>> tree{1, 2, 3, 4};
        b_tree<int, std::less<>> other;

        // Neither the iterators nor the pair of them are taken as keys.
        other.insert(tree.begin(), tree.end());
        auto it = tree.begin();
        tree.erase(it);
        std::ignore = tree.extract(tree.begin());

        expect_holds(tree, {3, 4});
        expect_holds(other, {1, 2, 3, 4});
    }

    // ── Node Handle Tests ───────────────────────────────────────────────────
    TEST_F(node_handle_tests, extract_and_insert__move_element) {
        using pointer_tree = b_tree<
            std::unique_ptr<int>,
            decltype([](const auto& lhs, const auto& rhs) {
                return *lhs < *rhs;
            })
        >;
        pointer_tree tree;
        for (const int value : {2, 1, 3}) {
            tree.insert(std::make_unique<int>(value));
        }
        const int* const element = tree.begin()->get();

        auto node = tree.extract(tree.begin());

        EXPECT_EQ(node.value().get(), element);
        EXPECT_EQ(tree.size(), 2u);

        *node.value() = 9;
        const auto [position, inserted, rest] = tree.insert(std::move(node));

        EXPECT_TRUE(inserted);
        EXPECT_EQ(position->get(), element);
        EXPECT_EQ(position, std::prev(tree.end()));
        EXPECT_TRUE(rest.empty());
        EXPECT_TRUE(node.empty());
        EXPECT_EQ(tree.size(), 3u);
    }

    TEST_F(node_handle_tests, insert__duplicate_or_empty) {
        int_tree tree{1, 2};
        int_tree other{2};

        auto result = tree.insert(other.extract(2));

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, tree.find(2));
        EXPECT_EQ(result.node.value(), 2);

        result = tree.insert(int_tree::node_type());

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, tree.end());
        EXPECT_TRUE(result.node.empty());
        EXPECT_TRUE(tree.extract(7).empty());
    }

    TEST_F(node_handle_tests, insert__hint) {
        int_tree tree{1, 3};
        int_tree other{2, 3};
        auto unique = other.extract(2);
        auto duplicate = other.extract(3);

        EXPECT_EQ(*tree.insert(tree.find(3), std::move(unique)), 2);
        EXPECT_EQ(
            tree.insert(tree.end(), std::move(duplicate)),
            tree.find(3)
        );
        EXPECT_TRUE(unique.empty());
        EXPECT_EQ(duplicate.value(), 3);
        EXPECT_EQ(
            tree.insert(tree.begin(), int_tree::node_type()),
            tree.end()
        );
        expect_holds(tree, {1, 2, 3});
    }

    TEST_F(node_handle_tests, merge__other_comparator) {
        int_tree tree{1, 3, 5};
        descending source{1, 2, 5, 6};

        tree.merge(source);

        expect_holds(tree, {1, 2, 3, 5, 6});
        expect_holds(source, {5, 1});

        tree.merge(descending{9, 0});
        tree.merge(tree);

        expect_holds(tree, {0, 1, 2, 3, 5, 6, 9});
    }

    // ── Shape Tests ─────────────────────────────────────────────────────────
    using shape_types = ::testing::Types<int, struct wide>;
    TYPED_TEST_SUITE(shape_tests, shape_types);

    TYPED_TEST(shape_tests, sorted_insertion__stays_balanced) {
        constexpr int size = 1'000;
        struct counted_checker<TypeParam> up;
        struct counted_checker<TypeParam> down;
        struct counted_checker<TypeParam> inward;
        for (int i = 0; i < size; ++i) {
            up.tree.insert(i);
            down.tree.insert(size - i);
            inward.tree.insert(i % 2 == 0 ? i : 2 * size - i);
            up.expect_balanced();
            down.expect_balanced();
            inward.expect_balanced();
        }
    }

    TYPED_TEST(shape_tests, hinted_insertion__stays_balanced) {
        struct counted_checker<TypeParam> outward;
        struct counted_checker<TypeParam> backward;
        outward.tree.insert({-1, 2'000});
        auto it = outward.tree.end();
        for (int i = 0; i < 1'000; ++i) {
            outward.tree.insert(outward.tree.end(), 2'000 + i);
            outward.tree.emplace_hint(outward.tree.begin(), -i);
            outward.expect_balanced();

            // Go down from the middle, always just before the last one.
            if (i == 0) {
                backward.tree.insert({-1, 1'000});
                it = std::prev(backward.tree.end());
            }
            backward.calls = 0;
            it = backward.tree.insert(it, 999 - i);
            EXPECT_EQ(backward.calls, 2);
            backward.expect_balanced();
        }
        EXPECT_TRUE(std::ranges::is_sorted(outward.tree));
        EXPECT_TRUE(std::ranges::is_sorted(backward.tree));
    }

    TYPED_TEST(shape_tests, erasing__stays_balanced) {
        struct counted_checker<TypeParam> front;
        struct counted_checker<TypeParam> back;
        struct counted_checker<TypeParam> random;
        front.tree.insert_range(shuffled(1'000));
        back.tree.insert_range(shuffled(1'000));
        random.tree.insert_range(shuffled(1'000));
        for (const int value : shuffled(1'000)) {
            front.tree.erase(front.tree.begin());
            std::ignore = back.tree.extract(std::prev(back.tree.end()));
            random.tree.erase(value);
            front.expect_balanced();
            back.expect_balanced();
            random.expect_balanced();
        }
        EXPECT_TRUE(random.tree.empty());
        EXPECT_EQ(random.stats.live, 0);
    }

    TYPED_TEST(shape_tests, merge__keeps_both_balanced) {
        struct counted_checker<TypeParam> checker;
        struct counted_checker<TypeParam> source;
        checker.tree.insert_range(std::views::iota(500, 700));
        source.tree.insert_range(std::views::iota(0, 1'000));

        // Each tree counts its own nodes, but their allocators are equal.
        checker.tree.merge(source.tree);

        EXPECT_EQ(checker.tree.size(), 1'000u);
        EXPECT_EQ(source.tree.size(), 200u);
        checker.expect_balanced();
        source.expect_balanced();
    }

    TYPED_TEST(shape_tests, copy__has_same_shape) {
        struct counted_checker<TypeParam> checker;
        checker.tree.insert_range(shuffled(500));
        const auto nodes = checker.stats.live;
        checker.calls = 0;

        auto copy = checker.tree;

        EXPECT_EQ(checker.calls, 0);
        EXPECT_EQ(checker.stats.live, 2 * nodes);
        EXPECT_TRUE(copy == checker.tree);
        for (int i = 0; i < 500; ++i) {
            EXPECT_EQ(*copy.find(i), i);
        }

        // The copy can go on being balanced. Its allocator isn't equal, so
        // this moves the elements one by one.
        checker.tree = std::move(copy);
        EXPECT_EQ(checker.stats.live, nodes);
        for (int i = 500; i < 1'000; ++i) {
            checker.tree.insert(i);
            checker.expect_balanced();
        }
        for (int i = 0; i < 900; ++i) {
            checker.tree.erase(i);
            checker.expect_balanced();
        }
    }

    TEST_F(method_tests, large_tree) {
        constexpr int size = 1'000'000;
        const int_tree tree(
            std::from_range,
            std::views::iota(0, size)
        );
        int_tree copy = tree;

        EXPECT_TRUE(copy == tree);
        EXPECT_EQ(*tree.find(size - 1), size - 1);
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
        const fixed_tree tree({1, 2}, fixed(&stats, 1));

        const fixed_tree copy = tree;
        const fixed_tree with_allocator(tree, fixed(&stats, 5));

        EXPECT_EQ(copy.get_allocator().id, 101);
        EXPECT_EQ(with_allocator.get_allocator().id, 5);
        expect_holds(with_allocator, {1, 2});
    }

    TEST_F(allocator_tests, move_constructor__equal_and_unequal) {
        struct allocation_stats stats;
        fixed_tree tree({2, 1}, fixed(&stats, 1));
        const auto it = tree.begin();

        fixed_tree equal(std::move(tree), fixed(&stats, 1));

        EXPECT_EQ(equal.begin(), it);
        expect_holds(tree, {});

        const fixed_tree unequal(std::move(equal), fixed(&stats, 2));

        EXPECT_NE(unequal.begin(), it);
        expect_holds(unequal, {1, 2});
        expect_holds(equal, {});
    }

    TEST_F(allocator_tests, assignment__propagates) {
        struct allocation_stats stats;

        {
            propagating_tree src_tree({1, 2}, propagating(&stats, 1));
            propagating_tree dst_tree({7, 8, 9}, propagating(&stats, 2));

            dst_tree = src_tree;

            EXPECT_EQ(dst_tree.get_allocator().id, 1);
            expect_holds(dst_tree, {1, 2});

            propagating_tree moved_to({9}, propagating(&stats, 3));
            const auto it = src_tree.begin();
            moved_to = std::move(src_tree);

            EXPECT_EQ(moved_to.get_allocator().id, 1);
            EXPECT_EQ(moved_to.begin(), it);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, assignment__keeps_allocator) {
        struct allocation_stats stats;

        {
            fixed_tree src_tree({1, 2}, fixed(&stats, 1));
            fixed_tree equal({9}, fixed(&stats, 1));
            fixed_tree unequal({9}, fixed(&stats, 2));
            const auto it = src_tree.begin();

            unequal = src_tree;

            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {1, 2});

            equal = std::move(src_tree);

            EXPECT_EQ(equal.begin(), it);

            unequal = std::move(equal);

            EXPECT_NE(unequal.begin(), it);
            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {1, 2});
            expect_holds(equal, {});
            static_assert(!std::is_nothrow_move_assignable_v<fixed_tree>);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        propagating_tree lhs({1}, propagating(&stats, 1));
        propagating_tree rhs({2}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        expect_holds(lhs, {2});
    }

    TEST_F(allocator_tests, polymorphic__reaches_elements) {
        std::pmr::monotonic_buffer_resource resource;
        containers::pmr::b_tree<std::pmr::string> tree(&resource);

        tree.emplace("a string too long for the small buffer");
        tree.insert("b");
        tree.insert(tree.end(), "c");

        for (const std::pmr::string& element : tree) {
            EXPECT_EQ(element.get_allocator().resource(), &resource);
        }

        // `polymorphic_allocator` can't be assigned, which copying mustn't
        // need.
        containers::pmr::b_tree<std::pmr::string> copy;
        copy = tree;

        EXPECT_EQ(copy, tree);
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            fixed_tree tree(fixed(&stats, 1));
            tree.insert_range(shuffled(100));
            tree.emplace(5);
            tree.emplace_hint(tree.begin(), 500);
            tree.erase(tree.begin());
            tree.erase(tree.find(10), tree.find(20));
            std::ignore = tree.extract(50);
            tree.insert(tree.extract(51));
            fixed_tree other({1000, 60}, fixed(&stats, 1));
            tree.merge(other);
            fixed_tree copy(tree, fixed(&stats, 3));
            copy = tree;
            copy = {1, 2, 3};
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    TEST_F(allocator_tests, insert__duplicate_allocates_nothing) {
        struct allocation_stats stats;
        fixed_tree tree({1, 2}, fixed(&stats, 1));
        const std::vector<int> values{1, 2};

        tree.insert(1);
        tree.insert(tree.begin(), 2);
        tree.insert_range(values);

        // Both elements are in one node.
        EXPECT_EQ(stats.allocations, 1);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, inserting__leaves_tree_unchanged) {
        throwing::countdown = -1;
        b_tree<struct throwing> tree{2, 1};
        const struct throwing value(5);
        const int live = throwing::live;

        const auto expect_unchanged = [&](auto&& insert) {
            throwing::countdown = 1;
            EXPECT_THROW(insert(), std::runtime_error);
            throwing::countdown = -1;
            EXPECT_THAT(tree, ElementsAre(1, 2));
            EXPECT_EQ(throwing::live, live);
        };

        expect_unchanged([&] { tree.insert(value); });
        expect_unchanged([&] { tree.insert(tree.end(), value); });
        expect_unchanged([&] { tree.emplace(value); });
        expect_unchanged([&] { tree.emplace_hint(tree.begin(), value); });
    }

    TEST_F(exception_tests, copying__leaks_nothing) {
        throwing::countdown = -1;
        const b_tree<struct throwing> tree{4, 2, 6, 1, 3, 5, 7};
        b_tree<struct throwing> other{8, 9};
        const int live = throwing::live;

        for (int fail_at = 1; fail_at <= 7; ++fail_at) {
            throwing::countdown = fail_at;
            EXPECT_THROW(auto copy = tree, std::runtime_error);

            throwing::countdown = fail_at;
            EXPECT_THROW(other = tree, std::runtime_error);

            throwing::countdown = -1;
            EXPECT_EQ(throwing::live, live);
            EXPECT_THAT(other, ElementsAre(8, 9));
        }
    }

    TEST_F(exception_tests, allocating__leaves_tree_unchanged) {
        using wide_allocator = struct test_allocator<struct wide, false>;
        using wide_tree = b_tree<
            struct wide,
            std::less<struct wide>,
            wide_allocator
        >;

        // Inserting may split a node at every level, so fail each time it
        // allocates one until it succeeds.
        struct allocation_stats stats;
        int failures = 0;

        {
            wide_tree tree(wide_allocator(&stats, 1));
            for (int i = 0; i < 1'000; ++i) {
                const auto old_end = tree.end();
                std::vector<const struct wide*> old_elements;
                for (const struct wide& element : tree) {
                    old_elements.push_back(&element);
                }

                for (int fail_at = 1; ; ++fail_at) {
                    stats.countdown = fail_at;
                    try {
                        tree.insert(tree.end(), i);
                        break;
                    } catch (const std::bad_alloc&) {
                        ++failures;
                        ASSERT_EQ(tree.end(), old_end);

                        // No element has even moved.
                        ASSERT_TRUE(
                            std::ranges::equal(
                                tree,
                                old_elements,
                                std::equal_to<>(),
                                [](const struct wide& element) {
                                    return &element;
                                }
                            )
                        );
                        ASSERT_TRUE(
                            std::ranges::equal(
                                tree,
                                std::views::iota(0, i),
                                std::equal_to<>()
                            )
                        );
                    }
                }
                stats.countdown = -1;
                ASSERT_TRUE(tree.contains(i));
            }

            stats.countdown = 5;
            EXPECT_THROW(wide_tree copy(tree), std::bad_alloc);
            stats.countdown = -1;
        }

        EXPECT_GT(failures, 100);
        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(exception_tests, moving_elements__leaves_source_valid) {
        struct allocation_stats stats;

        {
            fixed_tree src_tree(
                std::from_range,
                shuffled(1'000),
                fixed(&stats, 1)
            );

            stats.countdown = 5;
            EXPECT_THROW(
                fixed_tree(std::move(src_tree), fixed(&stats, 2)),
                std::bad_alloc
            );
            stats.countdown = -1;

            expect_holds(src_tree, {});
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(exception_tests, comparator__throws) {
        for (int fail_at = 1; fail_at <= 3; ++fail_at) {
            int calls = 0;
            int countdown = -1;
            struct allocation_stats stats;
            using tree_type =
                b_tree<int, struct counting_less, fixed>;

            {
                tree_type tree(
                    {4, 2, 6},
                    counting_less{&calls, &countdown},
                    fixed(&stats, 1)
                );
                tree_type source(
                    {1, 3, 5},
                    counting_less{&calls},
                    fixed(&stats, 1)
                );

                countdown = fail_at;
                EXPECT_THROW(tree.insert(3), std::runtime_error);
                countdown = fail_at;
                EXPECT_THROW(tree.emplace(3), std::runtime_error);
                countdown = -1;
                expect_holds(tree, {2, 4, 6});

                // Every element stays in one tree or the other.
                countdown = fail_at;
                EXPECT_THROW(tree.merge(source), std::runtime_error);
                countdown = -1;
                EXPECT_EQ(tree.size() + source.size(), 6u);
                EXPECT_TRUE(std::ranges::is_sorted(tree));
                EXPECT_TRUE(std::ranges::is_sorted(source));
            }

            EXPECT_EQ(stats.live, 0);
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, builds_at_compile_time) {
        static_assert([] {
            int_tree tree{5, 3, 8, 4};
            tree.insert(1);
            tree.emplace(9);
            tree.erase(5);
            int_tree copy = tree;
            copy.insert_range(std::views::iota(0, 3));
            copy.erase(copy.find(3), copy.find(9));
            return tree == int_tree{1, 3, 4, 8, 9} &&
                copy == int_tree{0, 1, 2, 9} &&
                copy < tree &&
                tree.contains(4) &&
                *tree.lower_bound(5) == 8 &&
                *tree.rbegin() == 9;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, splits_and_merges_at_compile_time) {
        constexpr auto exercise = [](auto tree) {
            for (int i = 0; i < 200; ++i) {
                tree.insert(i * 7 % 200);
            }
            auto copy = tree;
            for (int i = 0; i < 190; ++i) {
                tree.erase(i);
            }
            return copy.size() == 200 &&
                *copy.find(100) == 100 &&
                std::ranges::equal(
                    tree,
                    std::views::iota(190, 200),
                    std::equal_to<>()
                );
        };
        static_assert(exercise(int_tree()));
        static_assert(exercise(b_tree<struct wide>()));

        SUCCEED();
    }

    TEST_F(constexpr_tests, moves_elements_at_compile_time) {
        static_assert([] {
            int_tree tree{2, 4};
            descending source{1, 2, 3};
            tree.merge(source);
            auto node = tree.extract(4);
            node.value() = 0;
            tree.insert(std::move(node));
            int_tree other = std::move(tree);
            swap(tree, other);
            return tree == int_tree{0, 1, 2, 3} &&
                source.size() == 1 &&
                other.empty();
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, nested_trees_at_compile_time) {
        // A constant expression can't leak or read freed memory, so this also
        // checks that erasing by reference to an element is safe.
        static_assert([] {
            b_tree<int_tree> tree{{1}, {2, 3}, {}};
            tree.insert(*tree.begin());
            tree.erase(*tree.begin());
            return tree == b_tree<int_tree>{{2, 3}, {1}};
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_if__removes_matching) {
        int_tree tree(std::from_range, shuffled(10));

        EXPECT_EQ(
            containers::erase_if(tree, [](const int x) { return x % 2 == 0; }),
            5u
        );
        expect_holds(tree, {1, 3, 5, 7, 9});
    }

    TEST_F(function_tests, interface__matches_std) {
        // Runs the same calls on both containers, so this fails to compile,
        // or gives different results, wherever the two interfaces differ.
        const auto exercise = [](auto tree) {
            std::vector<long> log;
            const auto note = [&](const auto value) {
                log.push_back(static_cast<long>(value));
            };

            std::mt19937 random(1);
            for (int step = 0; step < 5000; ++step) {
                const int value = static_cast<int>(random() % 60);
                const auto length = std::ssize(tree);
                const auto offset =
                    static_cast<std::ptrdiff_t>(random()) % (length + 1);
                const auto position = std::next(tree.begin(), offset);

                auto other = tree;
                switch (random() % 12) {
                case 0:
                case 1: note(tree.insert(value).second); break;
                case 2: note(tree.emplace(value).second); break;
                case 3: note(*tree.insert(position, value)); break;
                case 4: note(*tree.emplace_hint(position, value)); break;
                case 5: tree.insert({value, value + 7, value - 3}); break;
                case 6: note(tree.erase(value)); break;
                case 7:
                    if (offset != length) {
                        const auto it = tree.erase(position);
                        note(it == tree.end());
                    }
                    break;
                case 8:
                    if (length > 30) {
                        tree.erase(position, tree.end());
                    }
                    break;
                case 9:
                    if (auto node = tree.extract(value)) {
                        node.value() += 1;
                        const auto result = tree.insert(std::move(node));
                        note(result.inserted);
                        note(*result.position);
                    }
                    break;
                case 10:
                    other.erase(other.begin(), other.lower_bound(value));
                    other.insert({value + 1, value + 2});
                    tree.merge(other);
                    note(other.size());
                    break;
                case 11:
                    other.insert(value);
                    tree.swap(other);
                    note(tree == other);
                    note(tree < other);
                    break;
                }

                note(tree.size());
                for (const int element : tree | std::views::reverse) {
                    note(element);
                }
                for (const int element : tree) {
                    note(element);
                }
                note(-1000);
            }
            return log;
        };

        // Not `EXPECT_EQ`, which takes minutes to print logs this long.
        EXPECT_TRUE(exercise(int_tree{1, 2}) == exercise(std::set{1, 2}));
    }
} // namespace containers::b_tree_testing
