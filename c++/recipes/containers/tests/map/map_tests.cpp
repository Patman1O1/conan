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
#include <map>
#include <memory>
#include <memory_resource>
#include <numeric>
#include <random>
#include <ranges>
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
#include <containers/map.hpp>

namespace containers::map_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::map;
    using ::testing::ElementsAre;
    using ::testing::Pair;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class access_tests : public ::testing::Test {};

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

            // A copied map gets an allocator with an id 100 higher, so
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
            auto operator=(const struct throwing& other) -> struct throwing& {
                tick();
                this->value = other.value;
                return *this;
            }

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
        using int_map = map<int, int>;

        using string_map = map<std::string, std::string>;

        using descending = map<int, int, std::greater<int>>;

        using dynamic_order = map<int, int, std::function<bool(int, int)>>;

        using text_map = map<struct text, int, struct text_less>;

        using counted_map = map<int, int, struct counting_less>;

        using element = std::pair<const int, int>;

        using elements = std::vector<std::pair<int, int>>;

        using propagating = struct test_allocator<element, true>;

        using fixed = struct test_allocator<element, false>;

        using propagating_map = map<int, int, std::less<int>, propagating>;

        using fixed_map = map<int, int, std::less<int>, fixed>;

        // ── `struct counted_checker` Definition ─────────────────────────────
        // A map that can tell how tall its tree is, from how many comparisons
        // it takes to look up its elements.
        struct counted_checker {
            // ── Fields ──────────────────────────────────────────────────────
            int calls = 0;

            counted_map values{counting_less{&calls}};

            // ── Constructors ────────────────────────────────────────────────
            counted_checker() = default;

            // The map points to `calls`, so this must stay in place.
            counted_checker(const struct counted_checker&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct counted_checker&
            ) -> struct counted_checker& = delete;

            // ── Methods ─────────────────────────────────────────────────────
            // Expects the tree to be no taller than a red-black tree of its
            // size can be, which is `2 * log2(size + 1)`.
            void expect_short() {
                const auto width = std::bit_width(this->values.size() + 1);
                const int tallest = 2 * static_cast<int>(width);

                for (const auto& [key, value] : this->values) {
                    this->calls = 0;
                    std::ignore = this->values.contains(key);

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

        // Each of `keys`, mapped to ten times itself.
        [[nodiscard]]
        auto tenfold(const auto& keys) -> elements {
            elements result;
            for (const int key : keys) {
                result.emplace_back(key, 10 * key);
            }
            return result;
        }

        // Expects `values` to hold `expected`, whichever way it is read.
        void expect_holds(const auto& values, const elements& expected) {
            const auto equal = [](const auto& lhs, const auto& rhs) {
                return lhs.first == rhs.first && lhs.second == rhs.second;
            };

            EXPECT_EQ(values.size(), expected.size());
            EXPECT_EQ(values.empty(), expected.empty());
            EXPECT_TRUE(std::ranges::equal(values, expected, equal));
            EXPECT_TRUE(
                std::ranges::equal(
                    values | std::views::reverse,
                    expected | std::views::reverse,
                    equal
                )
            );
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<int_map::key_type, int>);
        static_assert(std::is_same_v<int_map::mapped_type, int>);
        static_assert(std::is_same_v<int_map::value_type, element>);
        static_assert(std::is_same_v<int_map::key_compare, std::less<int>>);
        static_assert(
            std::is_same_v<int_map::allocator_type, std::allocator<element>>
        );
        static_assert(std::is_same_v<int_map::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_map::difference_type, std::ptrdiff_t>
        );
        static_assert(std::is_same_v<int_map::reference, element&>);
        static_assert(
            std::is_same_v<int_map::const_reference, const element&>
        );
        static_assert(std::is_same_v<int_map::pointer, element*>);
        static_assert(std::is_same_v<int_map::const_pointer, const element*>);
        static_assert(std::is_same_v<int_map::node_type::key_type, int>);
        static_assert(std::is_same_v<int_map::node_type::mapped_type, int>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, ranges_and_iterators) {
        static_assert(std::ranges::bidirectional_range<int_map>);
        static_assert(std::ranges::sized_range<const int_map>);
        static_assert(std::ranges::common_range<const int_map>);
        static_assert(
            std::is_same_v<std::ranges::range_reference_t<int_map>, element&>
        );
        static_assert(
            std::is_same_v<
                std::ranges::range_reference_t<const int_map>,
                const element&
            >
        );
        static_assert(sizeof(int_map::iterator) == sizeof(void*));
        static_assert(
            std::is_same_v<
                int_map::reverse_iterator,
                std::reverse_iterator<int_map::iterator>
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pmr_alias) {
        static_assert(
            std::is_same_v<
                containers::pmr::map<int, int>,
                map<
                    int,
                    int,
                    std::less<int>,
                    std::pmr::polymorphic_allocator<element>
                >
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_map values;

        expect_holds(values, {});
        static_assert(std::is_nothrow_default_constructible_v<int_map>);
    }

    TEST_F(constructor_tests, comparator_and_allocator_constructors) {
        struct allocation_stats stats;
        dynamic_order values{std::function<bool(int, int)>(std::greater<>())};
        const fixed_map with_allocator(fixed(&stats, 7));

        values.insert({{1, 10}, {3, 30}, {2, 20}});

        expect_holds(values, {{3, 30}, {2, 20}, {1, 10}});
        EXPECT_EQ(with_allocator.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 0);
        static_assert(!std::is_convertible_v<std::less<int>, int_map>);
        static_assert(
            !std::is_convertible_v<std::allocator<element>, int_map>
        );
    }

    TEST_F(constructor_tests, iterator_constructor) {
        // The first of two elements with the same key is kept.
        const elements src{{3, 30}, {1, 10}, {3, 31}, {2, 20}};
        const elements sorted{{1, 10}, {2, 20}, {3, 30}};
        struct allocation_stats stats;

        expect_holds(int_map(src.begin(), src.end()), sorted);
        expect_holds(
            descending(src.begin(), src.end(), std::greater<int>()),
            {{3, 30}, {2, 20}, {1, 10}}
        );
        expect_holds(
            fixed_map(src.begin(), src.end(), fixed(&stats, 1)),
            sorted
        );
    }

    TEST_F(constructor_tests, from_range_constructor) {
        const elements src{{3, 30}, {1, 10}, {3, 31}, {2, 20}};
        const elements sorted{{1, 10}, {2, 20}, {3, 30}};
        const auto doubled = [](const int i) { return std::pair(i, 2 * i); };
        std::istringstream input("6 4 5");
        struct allocation_stats stats;

        expect_holds(int_map(std::from_range, src), sorted);
        expect_holds(
            int_map(
                std::from_range,
                std::views::istream<int>(input) |
                    std::views::transform(doubled)
            ),
            {{4, 8}, {5, 10}, {6, 12}}
        );
        expect_holds(
            descending(std::from_range, src, std::greater<int>()),
            {{3, 30}, {2, 20}, {1, 10}}
        );
        expect_holds(
            fixed_map(std::from_range, src, fixed(&stats, 1)),
            sorted
        );
    }

    TEST_F(constructor_tests, from_range_constructor__tuples) {
        const std::vector<int> keys{2, 1};
        const std::vector<int> mapped{20, 10};

        const map values(std::from_range, std::views::zip(keys, mapped));

        expect_holds(values, {{1, 10}, {2, 20}});
        static_assert(std::is_same_v<decltype(values), const int_map>);
    }

    TEST_F(constructor_tests, initializer_list_constructor) {
        struct allocation_stats stats;

        expect_holds(
            int_map{{2, 20}, {3, 30}, {1, 10}, {2, 21}},
            {{1, 10}, {2, 20}, {3, 30}}
        );
        expect_holds(
            fixed_map({{2, 20}, {1, 10}}, fixed(&stats, 1)),
            {{1, 10}, {2, 20}}
        );
    }

    TEST_F(constructor_tests, copy_constructor) {
        const int_map src_map(std::from_range, tenfold(shuffled(200)));
        int_map dst_map = src_map;

        EXPECT_EQ(dst_map, src_map);

        dst_map.erase(5);
        dst_map.at(6) = 0;

        EXPECT_EQ(src_map.at(5), 50);
        EXPECT_EQ(src_map.at(6), 60);
        EXPECT_EQ(dst_map.size(), 199u);
        expect_holds(int_map(int_map()), {});
    }

    TEST_F(constructor_tests, move_constructor__keeps_nodes) {
        int_map src_map{{2, 20}, {1, 10}, {3, 30}};
        const int_map::const_iterator it = src_map.begin();
        const int_map dst_map = std::move(src_map);

        EXPECT_EQ(dst_map.begin(), it);
        expect_holds(dst_map, {{1, 10}, {2, 20}, {3, 30}});
        expect_holds(src_map, {});
        static_assert(std::is_nothrow_move_constructible_v<int_map>);

        src_map.insert({{5, 50}, {4, 40}});

        expect_holds(src_map, {{4, 40}, {5, 50}});
    }

    TEST_F(constructor_tests, move_constructor__leaves_comparator) {
        dynamic_order src_map({{1, 10}, {2, 20}}, std::greater<>());
        const dynamic_order dst_map = std::move(src_map);

        src_map.insert({{3, 30}, {4, 40}});

        expect_holds(dst_map, {{2, 20}, {1, 10}});
        expect_holds(src_map, {{4, 40}, {3, 30}});
    }

    TEST_F(constructor_tests, deduction_guides) {
        const elements src{{1, 10}, {2, 20}};
        const int_map elements_with_const_keys{{1, 10}};
        const std::greater<int> comp;
        const std::pmr::polymorphic_allocator<element> alloc;
        using pair = std::pair<int, int>;
        using pmr_map = containers::pmr::map<int, int>;
        using pmr_descending =
            containers::pmr::map<int, int, std::greater<int>>;

        const map a(src.begin(), src.end());
        const map b(src.begin(), src.end(), comp);
        const map c(src.begin(), src.end(), alloc);
        const map d(src.begin(), src.end(), comp, alloc);
        const map e(std::from_range, src);
        const map f(std::from_range, src, comp);
        const map g(std::from_range, src, alloc);
        const map h(std::from_range, src, comp, alloc);
        const map i{pair(1, 10), pair(2, 20)};
        const map j({pair(1, 10)}, comp);
        const map k({pair(1, 10)}, alloc);
        const map l({pair(1, 10)}, comp, alloc);
        const map m(std::from_range, elements_with_const_keys);

        static_assert(std::is_same_v<decltype(a), const int_map>);
        static_assert(std::is_same_v<decltype(b), const descending>);
        static_assert(std::is_same_v<decltype(c), const pmr_map>);
        static_assert(std::is_same_v<decltype(d), const pmr_descending>);
        static_assert(std::is_same_v<decltype(e), const int_map>);
        static_assert(std::is_same_v<decltype(f), const descending>);
        static_assert(std::is_same_v<decltype(g), const pmr_map>);
        static_assert(std::is_same_v<decltype(h), const pmr_descending>);
        static_assert(std::is_same_v<decltype(i), const int_map>);
        static_assert(std::is_same_v<decltype(j), const descending>);
        static_assert(std::is_same_v<decltype(k), const pmr_map>);
        static_assert(std::is_same_v<decltype(l), const pmr_descending>);
        static_assert(std::is_same_v<decltype(m), const int_map>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto key = std::make_shared<int>(1);
        const auto mapped = std::make_shared<int>(2);

        {
            const map<std::shared_ptr<int>, std::shared_ptr<int>> values{
                {key, mapped}
            };

            EXPECT_EQ(key.use_count(), 2);
            EXPECT_EQ(mapped.use_count(), 2);
        }

        EXPECT_EQ(key.use_count(), 1);
        EXPECT_EQ(mapped.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment) {
        const dynamic_order src_map({{1, 10}, {2, 20}}, std::greater<>());
        dynamic_order dst_map({{7, 70}, {8, 80}}, std::less<>());

        dst_map = src_map;
        dst_map.insert({3, 30});

        expect_holds(dst_map, {{3, 30}, {2, 20}, {1, 10}});
        expect_holds(src_map, {{2, 20}, {1, 10}});

        const auto& self = dst_map;
        dst_map = self;

        expect_holds(dst_map, {{3, 30}, {2, 20}, {1, 10}});
    }

    TEST_F(operator_tests, move_assignment__keeps_nodes) {
        int_map src_map{{2, 20}, {1, 10}};
        int_map dst_map{{9, 90}};
        const auto it = src_map.begin();

        dst_map = std::move(src_map);

        EXPECT_EQ(dst_map.begin(), it);
        expect_holds(dst_map, {{1, 10}, {2, 20}});
        expect_holds(src_map, {});
        static_assert(std::is_nothrow_move_assignable_v<int_map>);

        auto& self = dst_map;
        dst_map = std::move(self);

        expect_holds(dst_map, {{1, 10}, {2, 20}});
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_map values{{1, 10}, {2, 20}};

        values = {{5, 50}, {4, 40}, {5, 51}};

        expect_holds(values, {{4, 40}, {5, 50}});
    }

    TEST_F(operator_tests, equality__compares_keys_and_values) {
        EXPECT_EQ((int_map{{1, 1}, {2, 2}}), (int_map{{2, 2}, {1, 1}}));
        EXPECT_NE((int_map{{1, 1}}), (int_map{{1, 1}, {2, 2}}));
        EXPECT_NE((int_map{{1, 1}}), (int_map{{2, 1}}));
        EXPECT_NE((int_map{{1, 1}}), (int_map{{1, 2}}));
        static_assert(
            !std::equality_comparable<map<int, struct less_only>>
        );
        static_assert(
            !std::equality_comparable<map<struct less_only, int>>
        );
    }

    TEST_F(operator_tests, three_way__is_lexicographical) {
        EXPECT_LT((int_map{{1, 1}, {2, 2}}), (int_map{{1, 1}, {3, 0}}));
        EXPECT_LT((int_map{{1, 1}}), (int_map{{1, 1}, {2, 2}}));
        EXPECT_LT((int_map{{1, 1}, {5, 5}}), (int_map{{1, 2}}));
        EXPECT_GT((int_map{{2, 0}}), (int_map{{1, 9}}));

        const map<int, struct less_only> lhs{{1, {1}}};
        const map<int, struct less_only> rhs{{1, {2}}};

        EXPECT_TRUE(lhs < rhs);
        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        static_assert(
            std::is_same_v<
                decltype(int_map() <=> int_map()),
                std::strong_ordering
            >
        );
        static_assert(!std::totally_ordered<map<int, struct tens>>);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, observers) {
        const descending values{{1, 10}, {2, 20}};

        EXPECT_TRUE(values.key_comp()(2, 1));
        EXPECT_TRUE(values.value_comp()({2, 0}, {1, 9}));
        EXPECT_FALSE(values.value_comp()({1, 0}, {1, 9}));
        EXPECT_GT(values.max_size(), 1'000'000u);
        EXPECT_EQ(values.cbegin(), values.begin());
        EXPECT_EQ(values.cend(), values.end());
        EXPECT_EQ(values.rbegin()->first, 1);
        EXPECT_EQ(values.crbegin()->first, 1);
        EXPECT_EQ(std::distance(values.rbegin(), values.rend()), 2);
        EXPECT_EQ(values.crend(), values.rend());
        static_assert(
            !std::is_constructible_v<
                descending::value_compare,
                std::greater<int>
            >
        );
    }

    TEST_F(method_tests, iterators__change_mapped_values) {
        int_map values{{1, 10}, {2, 20}};

        for (auto& [key, value] : values) {
            value += key;
        }
        values.rbegin()->second *= 2;

        expect_holds(values, {{1, 11}, {2, 44}});
    }

    TEST_F(method_tests, insert__reports_whether_inserted) {
        string_map values;
        const string_map::value_type value("b", "1");

        const auto [first, first_inserted] = values.insert(value);
        const auto [second, second_inserted] = values.insert({"b", "2"});
        const auto [third, third_inserted] =
            values.insert(std::pair("a", "3"));

        EXPECT_TRUE(first_inserted);
        EXPECT_FALSE(second_inserted);
        EXPECT_EQ(second, first);
        EXPECT_TRUE(third_inserted);
        EXPECT_EQ(third, values.begin());
        EXPECT_THAT(values, ElementsAre(Pair("a", "3"), Pair("b", "1")));
    }

    TEST_F(method_tests, insert__duplicate_keeps_argument) {
        map<int, std::unique_ptr<int>> values;
        values.emplace(1, nullptr);
        auto value = std::pair(1, std::make_unique<int>(5));
        auto mapped = std::make_unique<int>(6);

        EXPECT_FALSE(values.insert(std::move(value)).second);
        values.insert(values.begin(), std::move(value));
        EXPECT_FALSE(values.emplace(1, std::move(mapped)).second);
        EXPECT_FALSE(values.try_emplace(1, std::move(mapped)).second);
        values.try_emplace(values.begin(), 1, std::move(mapped));

        EXPECT_EQ(*value.second, 5);
        EXPECT_EQ(*mapped, 6);
    }

    TEST_F(method_tests, insert__hint_never_changes_result) {
        for (int hint = 0; hint <= 5; ++hint) {
            for (int key = 0; key <= 10; ++key) {
                const elements src = tenfold(std::vector{5, 1, 7, 3, 9});
                std::map<int, int> expected(src.begin(), src.end());
                expected.insert({key, -1});
                const elements result(expected.begin(), expected.end());

                const auto expect_inserts = [&](const auto insert) {
                    int_map values(std::from_range, src);
                    const auto position = std::next(values.begin(), hint);
                    const auto it = insert(values, position);

                    EXPECT_EQ(it, values.find(key));
                    expect_holds(values, result);
                };

                expect_inserts([&](auto& values, const auto position) {
                    return values.insert(position, {key, -1});
                });
                expect_inserts([&](auto& values, const auto position) {
                    return values.emplace_hint(position, key, -1);
                });
                expect_inserts([&](auto& values, const auto position) {
                    return values.try_emplace(position, key, -1);
                });
            }
        }
    }

    TEST_F(method_tests, insert__good_hint_is_fast) {
        int calls = 0;
        counted_map values(counting_less{&calls});

        // Every key goes at the end, which the hint says.
        for (int i = 0; i < 1000; ++i) {
            values.try_emplace(values.end(), i, i);
        }

        EXPECT_LE(calls, 1000);

        calls = 0;
        const elements sorted(values.begin(), values.end());
        const counted_map copy(
            std::from_range,
            sorted,
            counting_less{&calls}
        );

        EXPECT_LE(calls, 1000);
    }

    TEST_F(method_tests, insert__ranges) {
        int_map values{{5, 0}};
        const elements src{{3, 30}, {5, 50}, {1, 10}};

        values.insert(src.begin(), src.end());
        values.insert({{4, 40}, {4, 41}});
        values.insert_range(tenfold(std::vector{0, 1, 9}));

        expect_holds(
            values,
            {{0, 0}, {1, 10}, {3, 30}, {4, 40}, {5, 0}, {9, 90}}
        );

        // Elements made from another type.
        string_map strings;
        const std::vector<std::pair<const char*, const char*>> literals{
            {"b", "1"},
            {"a", "2"},
            {"b", "3"}
        };
        strings.insert_range(literals);

        EXPECT_THAT(strings, ElementsAre(Pair("a", "2"), Pair("b", "1")));
    }

    TEST_F(method_tests, insert__moves_from_range) {
        std::vector<std::pair<int, std::unique_ptr<int>>> src;
        src.emplace_back(1, std::make_unique<int>(1));
        const int* const mapped = src.front().second.get();

        const map<int, std::unique_ptr<int>> values(
            std::from_range,
            src | std::views::as_rvalue
        );

        EXPECT_EQ(values.at(1).get(), mapped);
    }

    TEST_F(method_tests, emplace) {
        string_map values;

        const auto [it, inserted] = values.emplace(
            std::piecewise_construct,
            std::forward_as_tuple(3, 'x'),
            std::forward_as_tuple(2, 'y')
        );

        EXPECT_THAT(*it, Pair("xxx", "yy"));
        EXPECT_TRUE(inserted);
        EXPECT_FALSE(values.emplace("xxx", "z").second);
        EXPECT_FALSE(values.emplace(std::string("xxx"), "z").second);

        const auto hinted = values.emplace_hint(values.begin(), "a", "b");

        EXPECT_EQ(hinted, values.begin());
        EXPECT_EQ(values.emplace_hint(values.end(), "a", "c"), hinted);
        EXPECT_THAT(values, ElementsAre(Pair("a", "b"), Pair("xxx", "yy")));
    }

    TEST_F(method_tests, try_emplace) {
        string_map values;
        const std::string key = "b";

        const auto [it, inserted] = values.try_emplace(key, 3, 'x');

        EXPECT_THAT(*it, Pair("b", "xxx"));
        EXPECT_TRUE(inserted);
        EXPECT_EQ(values.try_emplace(key, "y"), std::pair(it, false));
        EXPECT_TRUE(values.try_emplace("a").second);
        EXPECT_THAT(values, ElementsAre(Pair("a", ""), Pair("b", "xxx")));

        std::string moved = "a long enough string to move";
        values.try_emplace(std::move(moved));

        EXPECT_TRUE(moved.empty());
    }

    TEST_F(method_tests, insert_or_assign) {
        string_map values;
        const std::string key = "b";

        EXPECT_TRUE(values.insert_or_assign(key, "1").second);

        const auto [it, inserted] = values.insert_or_assign("b", "2");

        EXPECT_FALSE(inserted);
        EXPECT_EQ(it->second, "2");
        EXPECT_EQ(values.insert_or_assign(values.end(), key, "3"), it);
        EXPECT_THAT(*values.insert_or_assign(it, "a", "4"), Pair("a", "4"));
        EXPECT_THAT(values, ElementsAre(Pair("a", "4"), Pair("b", "3")));
    }

    TEST_F(method_tests, pinned_elements) {
        // Nothing here may need to copy or move a key or mapped value.
        using pinned_map = map<struct pinned, struct pinned>;
        pinned_map values;
        for (const int key : {5, 2, 8, 6, 9}) {
            values.emplace(
                std::piecewise_construct,
                std::tuple(key),
                std::tuple(key)
            );
        }
        values.erase(values.begin());
        values.insert(values.extract(values.begin()));

        auto moved = std::move(values);
        values = std::move(moved);
        swap(values, moved);
        values.merge(moved);
        const pinned_map with_allocator(
            std::move(values),
            pinned_map::allocator_type()
        );

        EXPECT_EQ(with_allocator.size(), 4u);
        EXPECT_EQ(with_allocator.begin()->second.value, 5);

        map<int, struct pinned> mapped;
        mapped.try_emplace(1, 10);
        mapped.try_emplace(mapped.end(), 2, 20);

        EXPECT_EQ(mapped.at(2).value, 20);
    }

    TEST_F(method_tests, erase__every_position) {
        // Between them, these erase nodes with every arrangement of children.
        const elements src = tenfold(shuffled(40));
        for (int erased = 0; erased < 40; ++erased) {
            int_map values(std::from_range, src);
            std::map<int, int> expected(src.begin(), src.end());
            expected.erase(erased);

            const auto it = values.erase(values.find(erased));

            EXPECT_EQ(it, values.upper_bound(erased));
            expect_holds(values, {expected.begin(), expected.end()});
        }
    }

    TEST_F(method_tests, erase__keeps_iterators_and_references) {
        int_map values(std::from_range, tenfold(shuffled(100)));
        std::vector<int_map::iterator> kept;
        std::vector<const int*> addresses;
        for (auto it = values.begin(); it != values.end(); ++it) {
            if (it->first % 2 == 1) {
                kept.push_back(it);
                addresses.push_back(&it->second);
            }
        }

        for (int i = 0; i < 100; i += 2) {
            EXPECT_EQ(values.erase(i), 1u);
        }

        for (std::size_t i = 0; i < kept.size(); ++i) {
            const int key = 2 * static_cast<int>(i) + 1;

            EXPECT_THAT(*kept.at(i), Pair(key, 10 * key));
            EXPECT_EQ(&values.at(key), addresses.at(i));
        }
        EXPECT_EQ(std::next(kept.front()), kept.at(1));
    }

    TEST_F(method_tests, erase__range_and_key) {
        int_map values(
            std::from_range,
            tenfold(std::vector{4, 2, 6, 1, 3, 5, 7})
        );

        const auto it = values.erase(values.find(2), values.find(5));

        EXPECT_EQ(it->first, 5);
        expect_holds(values, {{1, 10}, {5, 50}, {6, 60}, {7, 70}});
        EXPECT_EQ(values.erase(4), 0u);
        EXPECT_EQ(values.erase(5), 1u);

        // The key may be the element's own.
        EXPECT_EQ(values.erase(values.begin()->first), 1u);
        EXPECT_EQ(values.erase(values.cbegin())->first, 7);
        expect_holds(values, {{7, 70}});

        EXPECT_EQ(values.erase(values.begin(), values.begin()),
                  values.begin());
        EXPECT_EQ(values.erase(values.begin(), values.end()), values.end());
        expect_holds(values, {});
    }

    TEST_F(method_tests, clear) {
        int_map values(std::from_range, tenfold(shuffled(100)));

        values.clear();
        values.clear();

        expect_holds(values, {});

        values.insert({1, 10});

        expect_holds(values, {{1, 10}});
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        dynamic_order lhs({{1, 10}, {2, 20}}, std::less<>());
        dynamic_order rhs({{3, 30}, {4, 40}}, std::greater<>());
        const auto it = lhs.begin();

        lhs.swap(rhs);
        lhs.insert({6, 60});
        rhs.insert({0, 0});

        EXPECT_EQ(it->first, 1);
        expect_holds(lhs, {{6, 60}, {4, 40}, {3, 30}});
        expect_holds(rhs, {{0, 0}, {1, 10}, {2, 20}});

        dynamic_order empty;
        empty.swap(rhs);

        expect_holds(rhs, {});
        expect_holds(empty, {{0, 0}, {1, 10}, {2, 20}});

        empty.swap(empty);

        expect_holds(empty, {{0, 0}, {1, 10}, {2, 20}});
        static_assert(std::is_nothrow_swappable_v<int_map>);
    }

    // ── Access Tests ────────────────────────────────────────────────────────
    TEST_F(access_tests, subscript__inserts_missing_keys) {
        string_map values;
        const std::string key = "b";
        std::string moved = "a long enough string to move";

        values[key] = "1";
        values["a"] += "2";
        values[key] += "3";
        values[std::move(moved)];

        EXPECT_TRUE(moved.empty());
        EXPECT_EQ(values.size(), 3u);
        EXPECT_EQ(values["a"], "2");
        EXPECT_EQ(values["b"], "13");
        EXPECT_EQ(values["a long enough string to move"], "");

        // The new value is zero, not uninitialized.
        int_map counts;

        EXPECT_EQ(++counts[7], 1);
    }

    TEST_F(access_tests, at__throws_for_missing_keys) {
        int_map values{{1, 10}};
        const int_map& view = values;

        values.at(1) = 11;

        EXPECT_EQ(view.at(1), 11);
        EXPECT_THROW(values.at(2) = 0, std::out_of_range);
        EXPECT_THROW(std::ignore = view.at(2), std::out_of_range);
        EXPECT_EQ(values.size(), 1u);
        static_assert(std::is_same_v<decltype(view.at(1)), const int&>);
    }

    TEST_F(access_tests, transparent__makes_no_needless_key) {
        text_map values;
        const text_map& view = values;
        const std::string_view key = "a";
        text::made = 0;

        values[key] = 1;
        values[key] += 1;
        values.at(key) += 1;

        EXPECT_EQ(view.at(key), 3);
        EXPECT_THROW(
            std::ignore = view.at(std::string_view("b")),
            std::out_of_range
        );

        EXPECT_FALSE(values.try_emplace(key, 7).second);
        EXPECT_FALSE(values.insert_or_assign(key, 8).second);
        values.try_emplace(values.begin(), key, 9);
        values.insert_or_assign(values.begin(), key, 10);

        EXPECT_EQ(view.at(key), 10);
        EXPECT_EQ(text::made, 1);

        EXPECT_TRUE(values.try_emplace(std::string_view("b"), 1).second);
        EXPECT_TRUE(values.insert_or_assign(std::string_view("c"), 2).second);

        EXPECT_EQ(values.size(), 3u);
        EXPECT_EQ(text::made, 3);
    }

    // ── Lookup Tests ────────────────────────────────────────────────────────
    TEST_F(lookup_tests, matches_std) {
        int_map values;
        std::map<int, int> expected;
        for (const int key : shuffled(50)) {
            values.insert({key * 2, key});
            expected.insert({key * 2, key});
        }

        const int_map& view = values;
        const auto offset = [&](const int_map::const_iterator it) {
            return std::distance(view.begin(), it);
        };
        const auto expected_offset = [&](const auto it) {
            return std::distance(expected.begin(), it);
        };

        for (int key = -1; key <= 100; ++key) {
            EXPECT_EQ(offset(view.find(key)),
                      expected_offset(expected.find(key)));
            EXPECT_EQ(offset(view.lower_bound(key)),
                      expected_offset(expected.lower_bound(key)));
            EXPECT_EQ(offset(view.upper_bound(key)),
                      expected_offset(expected.upper_bound(key)));
            EXPECT_EQ(view.count(key), expected.count(key));
            EXPECT_EQ(view.contains(key), expected.contains(key));

            const auto [first, last] = view.equal_range(key);
            EXPECT_EQ(first, view.lower_bound(key));
            EXPECT_EQ(last, view.upper_bound(key));

            // A map that isn't const finds the same elements.
            EXPECT_EQ(values.find(key), view.find(key));
            EXPECT_EQ(values.lower_bound(key), first);
            EXPECT_EQ(values.upper_bound(key), last);
            EXPECT_EQ(values.equal_range(key).first, first);
            EXPECT_EQ(values.equal_range(key).second, last);
        }

        values.find(4)->second = -1;

        EXPECT_EQ(view.at(4), -1);
    }

    TEST_F(lookup_tests, empty_map) {
        const int_map values;

        EXPECT_EQ(values.find(1), values.end());
        EXPECT_EQ(values.lower_bound(1), values.end());
        EXPECT_EQ(values.upper_bound(1), values.end());
        EXPECT_FALSE(values.contains(1));
        EXPECT_EQ(values.count(1), 0u);
    }

    TEST_F(lookup_tests, transparent__makes_no_key) {
        text_map values;
        values.emplace("a", 1);
        values.emplace("b", 2);
        text::made = 0;

        const std::string_view key = "b";
        const text_map& view = values;

        EXPECT_EQ(view.find(key), std::next(view.begin()));
        EXPECT_TRUE(view.contains(key));
        EXPECT_EQ(view.count(key), 1u);
        EXPECT_EQ(view.lower_bound(key), view.find(key));
        EXPECT_EQ(view.upper_bound(key), view.end());
        EXPECT_EQ(view.equal_range(key).second, view.end());
        EXPECT_EQ(values.find(key), view.find(key));
        EXPECT_EQ(values.lower_bound(key), view.find(key));
        EXPECT_EQ(values.upper_bound(key), view.end());
        EXPECT_EQ(values.equal_range(key).first, view.find(key));
        EXPECT_EQ(values.erase(key), 1u);
        EXPECT_FALSE(values.extract(key));
        EXPECT_EQ(text::made, 0);
    }

    TEST_F(lookup_tests, transparent__many_equivalent) {
        map<int, int, struct tens_less> values(
            std::from_range,
            tenfold(shuffled(50))
        );

        EXPECT_EQ(values.count(tens{2}), 10u);
        EXPECT_EQ(values.find(tens{2})->first, 20);
        EXPECT_EQ(values.lower_bound(tens{2})->first, 20);
        EXPECT_EQ(values.upper_bound(tens{2})->first, 30);
        EXPECT_EQ(values.erase(tens{2}), 10u);
        EXPECT_EQ(values.erase(tens{9}), 0u);
        EXPECT_EQ(values.size(), 40u);
        EXPECT_FALSE(values.contains(tens{2}));
        EXPECT_EQ(values.extract(tens{3}).key(), 30);
    }

    TEST_F(lookup_tests, transparent__iterators_stay_iterators) {
        map<int, int, std::less<>> values{{1, 1}, {2, 2}, {3, 3}, {4, 4}};
        map<int, int, std::less<>> other;

        // Neither the iterators nor the pair of them are taken as keys.
        other.insert(values.begin(), values.end());
        auto it = values.begin();
        values.erase(it);
        std::ignore = values.extract(values.begin());
        auto hint = other.begin();
        other.try_emplace(hint, 0, 0);

        expect_holds(values, {{3, 3}, {4, 4}});
        expect_holds(other, {{0, 0}, {1, 1}, {2, 2}, {3, 3}, {4, 4}});
    }

    // ── Node Handle Tests ───────────────────────────────────────────────────
    TEST_F(node_handle_tests, extract_and_insert__keep_element) {
        int_map values{{2, 20}, {1, 10}, {3, 30}};
        const auto* const first = &*values.begin();

        auto node = values.extract(values.begin());

        EXPECT_EQ(&node.key(), &first->first);
        expect_holds(values, {{2, 20}, {3, 30}});

        node.key() = 9;
        node.mapped() = 90;
        const auto [position, inserted, rest] =
            values.insert(std::move(node));

        EXPECT_TRUE(inserted);
        EXPECT_EQ(&*position, first);
        EXPECT_TRUE(rest.empty());
        EXPECT_TRUE(node.empty());
        expect_holds(values, {{2, 20}, {3, 30}, {9, 90}});
    }

    TEST_F(node_handle_tests, insert__duplicate_or_empty) {
        int_map values{{1, 10}, {2, 20}};
        int_map other{{2, 21}};

        auto result = values.insert(other.extract(2));

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, values.find(2));
        EXPECT_EQ(result.node.mapped(), 21);

        result = values.insert(int_map::node_type());

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, values.end());
        EXPECT_TRUE(result.node.empty());
        EXPECT_TRUE(values.extract(7).empty());
    }

    TEST_F(node_handle_tests, insert__hint) {
        int_map values{{1, 10}, {3, 30}};
        int_map other{{2, 20}, {3, 31}};
        auto unique = other.extract(2);
        auto duplicate = other.extract(3);

        EXPECT_THAT(
            *values.insert(values.find(3), std::move(unique)),
            Pair(2, 20)
        );
        EXPECT_EQ(
            values.insert(values.end(), std::move(duplicate)),
            values.find(3)
        );
        EXPECT_TRUE(unique.empty());
        EXPECT_EQ(duplicate.mapped(), 31);
        EXPECT_EQ(
            values.insert(values.begin(), int_map::node_type()),
            values.end()
        );
        expect_holds(values, {{1, 10}, {2, 20}, {3, 30}});
    }

    TEST_F(node_handle_tests, merge__other_comparator) {
        int_map values{{1, 10}, {3, 30}};
        descending source{{1, 11}, {2, 21}, {6, 61}};
        const auto& moved = *source.find(6);

        values.merge(source);

        expect_holds(values, {{1, 10}, {2, 21}, {3, 30}, {6, 61}});
        expect_holds(source, {{1, 11}});
        EXPECT_EQ(&moved, &*std::prev(values.end()));

        values.merge(descending{{9, 90}, {0, 0}});
        values.merge(values);

        expect_holds(
            values,
            {{0, 0}, {1, 10}, {2, 21}, {3, 30}, {6, 61}, {9, 90}}
        );
    }

    // ── Shape Tests ─────────────────────────────────────────────────────────
    TEST_F(shape_tests, sorted_insertion__stays_short) {
        // These orders make a tree that doesn't rebalance into a chain.
        constexpr int size = 1'000;
        counted_checker up;
        counted_checker down;
        counted_checker inward;
        for (int i = 0; i < size; ++i) {
            up.values.try_emplace(i);
            down.values.try_emplace(size - i);
            inward.values.try_emplace(i % 2 == 0 ? i : 2 * size - i);
            up.expect_short();
            down.expect_short();
            inward.expect_short();
        }
    }

    TEST_F(shape_tests, hinted_insertion__stays_short) {
        counted_checker checker;
        for (int i = 0; i < 1'000; ++i) {
            checker.values.try_emplace(checker.values.end(), i);
            checker.values.emplace_hint(checker.values.begin(), -i, i);
            checker.expect_short();
        }
    }

    TEST_F(shape_tests, erasing__stays_short) {
        // Erase from one side, so that the other becomes too tall.
        counted_checker front;
        counted_checker back;
        counted_checker random;
        front.values.insert_range(tenfold(shuffled(1'000)));
        back.values.insert_range(tenfold(shuffled(1'000)));
        random.values.insert_range(tenfold(shuffled(1'000)));
        for (const int key : shuffled(1'000)) {
            front.values.erase(front.values.begin());
            std::ignore = back.values.extract(std::prev(back.values.end()));
            random.values.erase(key);
            front.expect_short();
            back.expect_short();
            random.expect_short();
        }
        EXPECT_TRUE(random.values.empty());
    }

    TEST_F(shape_tests, merge__keeps_both_short) {
        counted_checker checker;
        counted_checker source;
        checker.values.insert_range(tenfold(std::views::iota(500, 700)));
        source.values.insert_range(tenfold(std::views::iota(0, 1'000)));

        checker.values.merge(source.values);

        EXPECT_EQ(checker.values.size(), 1'000u);
        EXPECT_EQ(source.values.size(), 200u);
        checker.expect_short();
        source.expect_short();
    }

    TEST_F(shape_tests, copy__keeps_balancing) {
        // A copy has the same shape, and must know its colors to stay short.
        counted_checker checker;
        checker.values.insert_range(tenfold(shuffled(500)));
        const counted_map original = checker.values;
        checker.values = original;
        checker.expect_short();

        for (int i = 500; i < 1'000; ++i) {
            checker.values.try_emplace(i);
            checker.expect_short();
        }
        for (int i = 0; i < 900; ++i) {
            checker.values.erase(i);
            checker.expect_short();
        }
    }

    TEST_F(shape_tests, large_map) {
        constexpr int size = 1'000'000;
        const int_map values(
            std::from_range,
            tenfold(std::views::iota(0, size))
        );
        int_map copy = values;

        EXPECT_TRUE(copy == values);
        EXPECT_EQ(values.at(size - 1), 10 * (size - 1));
        EXPECT_EQ(
            containers::erase_if(
                copy,
                [](const auto& value) { return value.first % 2 == 0; }
            ),
            500'000u
        );

        copy.clear();

        expect_holds(copy, {});
    }

    // ── Allocator Tests ─────────────────────────────────────────────────────
    TEST_F(allocator_tests, copy_constructor__selects_allocator) {
        struct allocation_stats stats;
        const fixed_map values({{1, 10}, {2, 20}}, fixed(&stats, 1));

        const fixed_map copy = values;
        const fixed_map with_allocator(values, fixed(&stats, 5));

        EXPECT_EQ(copy.get_allocator().id, 101);
        EXPECT_EQ(with_allocator.get_allocator().id, 5);
        expect_holds(with_allocator, {{1, 10}, {2, 20}});
    }

    TEST_F(allocator_tests, move_constructor__equal_and_unequal) {
        struct allocation_stats stats;
        fixed_map values({{2, 20}, {1, 10}}, fixed(&stats, 1));
        const fixed_map::const_iterator it = values.begin();

        fixed_map equal(std::move(values), fixed(&stats, 1));

        EXPECT_EQ(equal.begin(), it);
        expect_holds(values, {});

        const fixed_map unequal(std::move(equal), fixed(&stats, 2));

        EXPECT_NE(unequal.begin(), it);
        expect_holds(unequal, {{1, 10}, {2, 20}});
        expect_holds(equal, {});
    }

    TEST_F(allocator_tests, move_constructor__moves_mapped_values) {
        std::pmr::monotonic_buffer_resource first;
        std::pmr::monotonic_buffer_resource second;
        using pointer_map = containers::pmr::map<int, std::unique_ptr<int>>;
        pointer_map values(&first);
        const int* const mapped =
            values.emplace(1, new int(5)).first->second.get();

        const pointer_map moved(std::move(values), &second);

        EXPECT_EQ(moved.at(1).get(), mapped);
        EXPECT_TRUE(values.empty());
    }

    TEST_F(allocator_tests, assignment__propagates) {
        struct allocation_stats stats;

        {
            propagating_map src_map({{1, 10}}, propagating(&stats, 1));
            propagating_map dst_map({{7, 7}, {8, 8}}, propagating(&stats, 2));

            dst_map = src_map;

            EXPECT_EQ(dst_map.get_allocator().id, 1);
            expect_holds(dst_map, {{1, 10}});

            propagating_map moved_to({{9, 90}}, propagating(&stats, 3));
            const auto it = src_map.begin();
            moved_to = std::move(src_map);

            EXPECT_EQ(moved_to.get_allocator().id, 1);
            EXPECT_EQ(moved_to.begin(), it);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, assignment__keeps_allocator) {
        struct allocation_stats stats;

        {
            fixed_map src_map({{1, 10}, {2, 20}}, fixed(&stats, 1));
            fixed_map equal({{9, 90}}, fixed(&stats, 1));
            fixed_map unequal({{9, 90}}, fixed(&stats, 2));
            const auto it = src_map.begin();

            unequal = src_map;

            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {{1, 10}, {2, 20}});

            equal = std::move(src_map);

            EXPECT_EQ(equal.begin(), it);

            unequal = std::move(equal);

            EXPECT_NE(unequal.begin(), it);
            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {{1, 10}, {2, 20}});
            expect_holds(equal, {});
            static_assert(!std::is_nothrow_move_assignable_v<fixed_map>);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        propagating_map lhs({{1, 10}}, propagating(&stats, 1));
        propagating_map rhs({{2, 20}}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        expect_holds(lhs, {{2, 20}});
    }

    TEST_F(allocator_tests, polymorphic__reaches_elements) {
        std::pmr::monotonic_buffer_resource resource;
        using string = std::pmr::string;
        using pmr_map = containers::pmr::map<string, string>;
        pmr_map values(&resource);

        values.emplace("a string too long for the small buffer", "1");
        values.insert({"b", "2"});
        values.try_emplace("c", "3");
        values.insert_or_assign("d", "4");
        values["e"];

        EXPECT_EQ(values.size(), 5u);
        for (const auto& [key, value] : values) {
            EXPECT_EQ(key.get_allocator().resource(), &resource);
            EXPECT_EQ(value.get_allocator().resource(), &resource);
        }

        // `polymorphic_allocator` can't be assigned, which copying mustn't
        // need.
        pmr_map copy;
        copy = values;

        EXPECT_EQ(copy, values);
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            fixed_map values(fixed(&stats, 1));
            values.insert_range(tenfold(shuffled(100)));
            values.emplace(5, 5);
            values.emplace(std::pair(5L, 5L));
            values.emplace_hint(values.begin(), 500, 5);
            values.insert_or_assign(501, 5);
            values[502] = 5;
            values.erase(values.begin());
            values.erase(values.find(10), values.find(20));
            std::ignore = values.extract(50);
            values.insert(values.extract(51));
            fixed_map other({{1000, 1}, {60, 6}}, fixed(&stats, 1));
            values.merge(other);
            fixed_map copy(values, fixed(&stats, 3));
            copy = values;
            copy = {{1, 1}, {2, 2}};
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    TEST_F(allocator_tests, insert__duplicate_allocates_nothing) {
        struct allocation_stats stats;
        fixed_map values({{1, 10}, {2, 20}}, fixed(&stats, 1));
        const elements src{{1, 0}, {2, 0}};

        values.insert({1, 0});
        values.insert(values.begin(), {2, 0});
        values.insert_range(src);
        values.emplace(1, 0);
        values.try_emplace(1, 0);
        values.insert_or_assign(1, 0);
        ++values[1];

        EXPECT_EQ(stats.allocations, 2);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, inserting__leaves_map_unchanged) {
        throwing::countdown = -1;
        map<int, struct throwing> values;
        values.try_emplace(2, 20);
        values.try_emplace(1, 10);
        const std::pair<const int, struct throwing> value(5, 50);
        const int live = throwing::live;

        const auto expect_unchanged = [&](auto&& insert) {
            throwing::countdown = 1;
            EXPECT_THROW(insert(), std::runtime_error);
            throwing::countdown = -1;
            EXPECT_EQ(values.size(), 2u);
            EXPECT_EQ(values.at(1).value, 10);
            EXPECT_EQ(values.at(2).value, 20);
            EXPECT_EQ(throwing::live, live);
        };

        expect_unchanged([&] { values.insert(value); });
        expect_unchanged([&] { values.insert(values.end(), value); });
        expect_unchanged([&] { values.emplace(value); });
        expect_unchanged([&] { values.emplace_hint(values.begin(), value); });
        expect_unchanged([&] { values.try_emplace(5, value.second); });
        expect_unchanged([&] { values.insert_or_assign(5, value.second); });
    }

    TEST_F(exception_tests, copying__leaks_nothing) {
        throwing::countdown = -1;
        map<struct throwing, int> values;
        for (const int key : {4, 2, 6, 1, 3, 5, 7}) {
            values.try_emplace(key, key);
        }
        map<struct throwing, int> other;
        other.try_emplace(8, 8);
        const map<struct throwing, int>& source = values;
        const int live = throwing::live;

        for (int fail_at = 1; fail_at <= 7; ++fail_at) {
            throwing::countdown = fail_at;
            EXPECT_THROW(auto copy = source, std::runtime_error);

            throwing::countdown = fail_at;
            EXPECT_THROW(other = source, std::runtime_error);

            throwing::countdown = -1;
            EXPECT_EQ(throwing::live, live);
            EXPECT_EQ(other.size(), 1u);
            EXPECT_EQ(other.at(8), 8);
        }
    }

    TEST_F(exception_tests, moving_elements__leaves_source_valid) {
        using element_type = std::pair<const int, struct throwing>;
        using allocator = struct test_allocator<element_type, false>;
        using throwing_map =
            map<int, struct throwing, std::less<int>, allocator>;

        throwing::countdown = -1;
        struct allocation_stats stats;
        const int live = throwing::live;
        throwing_map src_map(allocator(&stats, 1));
        for (const int key : {2, 1, 3}) {
            src_map.try_emplace(key, key);
        }

        throwing::countdown = 2;

        EXPECT_THROW(
            throwing_map(std::move(src_map), allocator(&stats, 2)),
            std::runtime_error
        );
        throwing::countdown = -1;
        EXPECT_TRUE(src_map.empty());
        EXPECT_EQ(throwing::live, live);
        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(exception_tests, comparator__throws) {
        for (int fail_at = 1; fail_at <= 3; ++fail_at) {
            int calls = 0;
            int countdown = -1;
            struct allocation_stats stats;
            using map_type = map<int, int, struct counting_less, fixed>;

            {
                map_type values(
                    {{4, 40}, {2, 20}, {6, 60}},
                    counting_less{&calls, &countdown},
                    fixed(&stats, 1)
                );
                map_type source(
                    {{1, 10}, {3, 30}, {5, 50}},
                    counting_less{&calls},
                    fixed(&stats, 1)
                );

                countdown = fail_at;
                EXPECT_THROW(values.insert({3, 0}), std::runtime_error);
                countdown = fail_at;
                EXPECT_THROW(
                    values.emplace(std::pair(3L, 0L)),
                    std::runtime_error
                );
                countdown = -1;
                expect_holds(values, {{2, 20}, {4, 40}, {6, 60}});

                // Every element stays in one map or the other.
                countdown = fail_at;
                EXPECT_THROW(values.merge(source), std::runtime_error);
                countdown = -1;
                EXPECT_EQ(values.size() + source.size(), 6u);
                EXPECT_TRUE(std::ranges::is_sorted(values));
                EXPECT_TRUE(std::ranges::is_sorted(source));
            }

            EXPECT_EQ(stats.live, 0);
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, builds_at_compile_time) {
        static_assert([] {
            int_map values{{5, 50}, {3, 30}, {8, 80}, {4, 40}};
            values.insert({1, 10});
            values.emplace(9, 90);
            values[7] = 70;
            values.insert_or_assign(7, 71);
            values.try_emplace(7, 72);
            values.erase(5);
            int_map copy = values;
            copy.erase(copy.find(3), copy.find(9));
            const int_map expected{
                {1, 10},
                {3, 30},
                {4, 40},
                {7, 71},
                {8, 80},
                {9, 90}
            };
            return values == expected &&
                copy == int_map{{1, 10}, {9, 90}} &&
                values < copy &&
                values.at(4) == 40 &&
                values.lower_bound(5)->first == 7 &&
                values.rbegin()->second == 90;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, moves_nodes_at_compile_time) {
        static_assert([] {
            int_map values{{2, 20}, {4, 40}};
            descending source{{1, 10}, {2, 21}, {3, 30}};
            values.merge(source);
            auto node = values.extract(4);
            const bool extracted = node.key() == 4;
            node.mapped() = 41;
            values.insert(std::move(node));
            int_map other = std::move(values);
            swap(values, other);
            return extracted &&
                values == int_map{{1, 10}, {2, 20}, {3, 30}, {4, 41}} &&
                source.size() == 1 &&
                other.empty();
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, rebalances_at_compile_time) {
        // A constant expression can't leak or read freed memory.
        static_assert([] {
            int_map values;
            for (int i = 0; i < 64; ++i) {
                values.try_emplace(i * 37 % 64, i);
            }
            for (int i = 0; i < 64; i += 2) {
                values.erase(i * 23 % 64);
            }
            return values.size() == 32 && std::ranges::is_sorted(values);
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_if__removes_matching) {
        int_map values(std::from_range, tenfold(shuffled(6)));

        EXPECT_EQ(
            containers::erase_if(
                values,
                [](const auto& value) { return value.second % 20 == 0; }
            ),
            3u
        );
        expect_holds(values, {{1, 10}, {3, 30}, {5, 50}});
    }

    TEST_F(function_tests, interface__matches_std) {
        // Runs the same calls on both containers, so this fails to compile,
        // or gives different results, wherever the two interfaces differ.
        const auto exercise = [](auto values) {
            std::vector<long> log;
            const auto note = [&](const auto value) {
                log.push_back(static_cast<long>(value));
            };

            std::mt19937 random(1);
            for (int step = 0; step < 5000; ++step) {
                const int key = static_cast<int>(random() % 60);
                const auto length = std::ssize(values);
                const auto offset =
                    static_cast<std::ptrdiff_t>(random()) % (length + 1);
                const auto position = std::next(values.begin(), offset);

                auto other = values;
                switch (random() % 15) {
                case 0: note(values.insert({key, step}).second); break;
                case 1: note(values.emplace(key, step).second); break;
                case 2: note(values.try_emplace(key, step).second); break;
                case 3:
                    note(values.insert_or_assign(key, step).second);
                    break;
                case 4: values[key] += step; break;
                case 5:
                    note(values.insert(position, {key, step})->second);
                    break;
                case 6:
                    note(values.emplace_hint(position, key, step)->second);
                    break;
                case 7:
                    note(values.try_emplace(position, key, step)->second);
                    note(values.insert_or_assign(position, key, 1)->second);
                    break;
                case 8:
                    values.insert({{key, 1}, {key + 7, 2}, {key - 3, 3}});
                    break;
                case 9: note(values.erase(key)); break;
                case 10:
                    if (offset != length) {
                        note(values.erase(position) == values.end());
                    }
                    break;
                case 11:
                    if (length > 30) {
                        values.erase(position, values.end());
                    }
                    break;
                case 12:
                    if (auto node = values.extract(key)) {
                        node.key() += 1;
                        node.mapped() += 1;
                        const auto result = values.insert(std::move(node));
                        note(result.inserted);
                        note(result.position->second);
                    }
                    break;
                case 13:
                    other.erase(other.begin(), other.lower_bound(key));
                    other.insert({{key + 1, step}, {key + 2, step}});
                    values.merge(other);
                    note(other.size());
                    break;
                case 14:
                    other.insert({key, step});
                    values.swap(other);
                    note(values == other);
                    note(values < other);
                    note(values.at(key));
                    break;
                }

                note(values.size());
                for (const auto& element : values | std::views::reverse) {
                    note(element.first);
                }
                for (const auto& [first, second] : values) {
                    note(first);
                    note(second);
                }
                note(-1000);
            }
            return log;
        };

        // Not `EXPECT_EQ`, which takes minutes to print logs this long.
        EXPECT_TRUE(
            exercise(int_map{{1, 1}, {2, 2}}) ==
            exercise(std::map<int, int>{{1, 1}, {2, 2}})
        );
    }
} // namespace containers::map_testing
