// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <numeric>
#include <random>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/hash_table.hpp>

namespace containers::hash_table_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::hash_table;
    using ::testing::UnorderedElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class lookup_tests : public ::testing::Test {};

        class bucket_tests : public ::testing::Test {};

        class node_handle_tests : public ::testing::Test {};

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

            // A copied table gets an allocator with an id 100 higher, so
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
            friend auto operator==(
                const struct throwing&,
                const struct throwing&
            ) noexcept -> bool = default;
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
            friend auto operator==(
                const struct pinned&,
                const struct pinned&
            ) noexcept -> bool = default;
        };

        // ── `struct value_hash` Definition ──────────────────────────────────
        // Hashes the types above by their value.
        struct value_hash {
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(const auto& key) const noexcept -> std::size_t {
                return static_cast<std::size_t>(key.value);
            }
        };

        // ── `struct few_hash` Definition ────────────────────────────────────
        // Has only `Count` different hashes, so that many keys share each
        // bucket. Unlike `std::hash`, it works at compile time.
        template<int Count>
        struct few_hash {
            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto operator()(
                const int key
            ) const noexcept -> std::size_t {
                return static_cast<std::size_t>(key % Count);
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

        // ── `struct text_hash` Definition ───────────────────────────────────
        struct text_hash {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(const struct text& key) const -> std::size_t {
                return (*this)(std::string_view(key.value));
            }

            [[nodiscard]]
            auto operator()(const std::string_view key) const -> std::size_t {
                return std::hash<std::string_view>()(key);
            }
        };

        // ── `struct text_equal` Definition ──────────────────────────────────
        struct text_equal {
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
                return view(lhs) == view(rhs);
            }
        };

        // ── `struct transparent_hash` Definition ────────────────────────────
        struct transparent_hash : public std::hash<int> {
            // ── Type Aliases ────────────────────────────────────────────────
            using is_transparent = void;
        };

        // ── `struct call_limit` Definition ──────────────────────────────────
        // Counts calls, and throws on the one that takes `countdown` to 0.
        struct call_limit {
            // ── Fields ──────────────────────────────────────────────────────
            int calls = 0;

            // -1 never throws.
            int countdown = -1;

            // ── Methods ─────────────────────────────────────────────────────
            void tick() {
                ++this->calls;
                if (this->countdown > 0 && --this->countdown == 0) {
                    throw std::runtime_error("call_limit");
                }
            }
        };

        // ── `struct counting_hash` Definition ───────────────────────────────
        struct counting_hash {
            // ── Fields ──────────────────────────────────────────────────────
            struct call_limit* limit;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(const int key) const -> std::size_t {
                this->limit->tick();
                return static_cast<std::size_t>(key);
            }
        };

        // ── `struct counting_equal` Definition ──────────────────────────────
        struct counting_equal {
            // ── Fields ──────────────────────────────────────────────────────
            struct call_limit* limit;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(const int lhs, const int rhs) const -> bool {
                this->limit->tick();
                return lhs == rhs;
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_table = hash_table<int>;

        using string_table = hash_table<std::string>;

        // Every bucket in use holds many keys.
        using crowded_table = hash_table<int, struct few_hash<3>>;

        using dynamic_table = hash_table<
            int,
            std::function<std::size_t(int)>,
            std::function<bool(int, int)>
        >;

        using text_table =
            hash_table<struct text, struct text_hash, struct text_equal>;

        using counted_table =
            hash_table<int, struct counting_hash, struct counting_equal>;

        using propagating = struct test_allocator<int, true>;

        using fixed = struct test_allocator<int, false>;

        using propagating_table =
            hash_table<int, std::hash<int>, std::equal_to<int>, propagating>;

        using fixed_table =
            hash_table<int, std::hash<int>, std::equal_to<int>, fixed>;

        // ── Functions ───────────────────────────────────────────────────────
        // The numbers from 0 up to `size` in a fixed random order.
        [[nodiscard]]
        auto shuffled(const int size) -> std::vector<int> {
            std::vector<int> values(static_cast<std::size_t>(size));
            std::iota(values.begin(), values.end(), 0);
            std::ranges::shuffle(values, std::mt19937(42));
            return values;
        }

        [[nodiscard]]
        auto sorted(const auto& table) -> std::vector<int> {
            std::vector<int> values(table.begin(), table.end());
            std::ranges::sort(values);
            return values;
        }

        // Expects `table` to hold `values`, which must be sorted, whether it
        // is read whole, by bucket or by key.
        void expect_holds(const auto& table, const std::vector<int>& values) {
            EXPECT_EQ(table.size(), values.size());
            EXPECT_EQ(table.empty(), values.empty());
            EXPECT_EQ(sorted(table), values);
            EXPECT_LE(table.load_factor(), table.max_load_factor());

            std::vector<int> by_bucket;
            for (std::size_t n = 0; n < table.bucket_count(); ++n) {
                EXPECT_EQ(
                    table.bucket_size(n),
                    static_cast<std::size_t>(
                        std::distance(table.cbegin(n), table.cend(n))
                    )
                );
                for (auto it = table.begin(n); it != table.end(n); ++it) {
                    EXPECT_EQ(table.bucket(*it), n);
                    by_bucket.push_back(*it);
                }
            }
            std::ranges::sort(by_bucket);
            EXPECT_EQ(by_bucket, values);

            for (auto it = table.begin(); it != table.end(); ++it) {
                EXPECT_EQ(table.find(*it), it);
            }
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, member_types) {
        static_assert(std::is_same_v<int_table::key_type, int>);
        static_assert(std::is_same_v<int_table::value_type, int>);
        static_assert(std::is_same_v<int_table::hasher, std::hash<int>>);
        static_assert(
            std::is_same_v<int_table::key_equal, std::equal_to<int>>
        );
        static_assert(
            std::is_same_v<int_table::allocator_type, std::allocator<int>>
        );
        static_assert(std::is_same_v<int_table::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_table::difference_type, std::ptrdiff_t>
        );
        static_assert(std::is_same_v<int_table::reference, int&>);
        static_assert(std::is_same_v<int_table::const_reference, const int&>);
        static_assert(std::is_same_v<int_table::pointer, int*>);
        static_assert(std::is_same_v<int_table::const_pointer, const int*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, ranges_and_iterators) {
        static_assert(std::ranges::forward_range<int_table>);
        static_assert(!std::ranges::bidirectional_range<int_table>);
        static_assert(std::ranges::sized_range<const int_table>);
        static_assert(std::ranges::common_range<const int_table>);
        static_assert(sizeof(int_table::iterator) == sizeof(void*));
        static_assert(std::forward_iterator<int_table::local_iterator>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, pmr_alias) {
        static_assert(
            std::is_same_v<
                containers::pmr::hash_table<int>,
                hash_table<
                    int,
                    std::hash<int>,
                    std::equal_to<int>,
                    std::pmr::polymorphic_allocator<int>
                >
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_table table;

        expect_holds(table, {});
        EXPECT_EQ(table.bucket_count(), 0u);
        EXPECT_EQ(table.find(1), table.end());
        static_assert(std::is_nothrow_default_constructible_v<int_table>);
    }

    TEST_F(constructor_tests, bucket_count_constructors) {
        struct allocation_stats stats;
        struct call_limit limit;
        const fixed alloc(&stats, 7);

        const int_table table(100);
        const counted_table with_functions(
            100,
            counting_hash{&limit},
            counting_equal{&limit}
        );
        const fixed_table with_allocator(100, alloc);
        const fixed_table with_hash(100, std::hash<int>(), alloc);
        const fixed_table only_allocator(alloc);

        EXPECT_GE(table.bucket_count(), 100u);
        EXPECT_GE(with_functions.bucket_count(), 100u);
        EXPECT_EQ(with_functions.hash_function().limit, &limit);
        EXPECT_EQ(with_functions.key_eq().limit, &limit);
        EXPECT_GE(with_allocator.bucket_count(), 100u);
        EXPECT_EQ(with_allocator.get_allocator().id, 7);
        EXPECT_GE(with_hash.bucket_count(), 100u);
        EXPECT_EQ(with_hash.get_allocator().id, 7);
        EXPECT_EQ(only_allocator.bucket_count(), 0u);
        EXPECT_EQ(only_allocator.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 2);
        static_assert(!std::is_convertible_v<std::size_t, int_table>);
        static_assert(!std::is_convertible_v<std::allocator<int>, int_table>);
    }

    TEST_F(constructor_tests, iterator_constructors) {
        const std::vector<int> values{3, 1, 3, 2};
        std::istringstream input("6 4 5 4");
        struct allocation_stats stats;
        const fixed alloc(&stats, 1);
        const std::hash<int> hash;

        expect_holds(int_table(values.begin(), values.end()), {1, 2, 3});
        expect_holds(
            int_table(
                std::istream_iterator<int>(input),
                std::istream_iterator<int>()
            ),
            {4, 5, 6}
        );

        const int_table with_count(values.begin(), values.end(), 100);

        expect_holds(with_count, {1, 2, 3});
        EXPECT_GE(with_count.bucket_count(), 100u);
        expect_holds(
            fixed_table(values.begin(), values.end(), alloc),
            {1, 2, 3}
        );
        expect_holds(
            fixed_table(values.begin(), values.end(), 5, alloc),
            {1, 2, 3}
        );
        expect_holds(
            fixed_table(values.begin(), values.end(), 5, hash, alloc),
            {1, 2, 3}
        );
    }

    TEST_F(constructor_tests, from_range_constructors) {
        const std::vector<int> values{3, 1, 3, 2};
        std::istringstream input("6 4 5");
        struct allocation_stats stats;
        const fixed alloc(&stats, 1);
        const std::hash<int> hash;

        expect_holds(int_table(std::from_range, values), {1, 2, 3});
        expect_holds(
            int_table(std::from_range, std::views::istream<int>(input)),
            {4, 5, 6}
        );
        expect_holds(
            fixed_table(std::from_range, values, alloc),
            {1, 2, 3}
        );
        expect_holds(
            fixed_table(std::from_range, values, 5, alloc),
            {1, 2, 3}
        );
        expect_holds(
            fixed_table(std::from_range, values, 5, hash, alloc),
            {1, 2, 3}
        );
    }

    TEST_F(constructor_tests, initializer_list_constructors) {
        struct allocation_stats stats;
        const fixed alloc(&stats, 1);
        const std::hash<int> hash;

        expect_holds(int_table{2, 3, 1, 2}, {1, 2, 3});
        expect_holds(fixed_table({2, 1}, alloc), {1, 2});
        expect_holds(fixed_table({2, 1}, 5, alloc), {1, 2});
        expect_holds(fixed_table({2, 1}, 5, hash, alloc), {1, 2});
        expect_holds(int_table(std::initializer_list<int>{}), {});
    }

    TEST_F(constructor_tests, ranges__rehash_once) {
        struct allocation_stats stats;
        const fixed_table table(
            std::from_range,
            shuffled(1'000),
            fixed(&stats, 1)
        );

        // One for each node, and one for the buckets.
        EXPECT_EQ(stats.allocations, 1'001);

        const fixed_table empty(
            std::from_range,
            std::vector<int>(),
            fixed(&stats, 1)
        );

        EXPECT_EQ(stats.allocations, 1'001);
    }

    TEST_F(constructor_tests, copy_constructor) {
        int_table src_table(std::from_range, shuffled(200));
        src_table.max_load_factor(3.0F);
        int_table dst_table = src_table;

        EXPECT_EQ(dst_table, src_table);
        EXPECT_EQ(dst_table.max_load_factor(), 3.0F);

        dst_table.erase(5);

        EXPECT_TRUE(src_table.contains(5));
        expect_holds(src_table, std::ranges::to<std::vector>(
            std::views::iota(0, 200)
        ));
        EXPECT_EQ(sorted(dst_table).size(), 199u);
    }

    TEST_F(constructor_tests, copy_constructor__calls_no_functions) {
        struct call_limit limit;
        const counted_table src_table(
            std::from_range,
            shuffled(100),
            0,
            counting_hash{&limit},
            counting_equal{&limit}
        );
        limit.calls = 0;

        const counted_table dst_table = src_table;

        EXPECT_EQ(limit.calls, 0);
        EXPECT_TRUE(std::ranges::equal(dst_table, src_table));
    }

    TEST_F(constructor_tests, move_constructor__keeps_nodes) {
        int_table src_table{2, 1, 3};
        const auto it = src_table.find(2);
        const int_table dst_table = std::move(src_table);

        EXPECT_EQ(dst_table.find(2), it);
        expect_holds(dst_table, {1, 2, 3});
        expect_holds(src_table, {});
        static_assert(std::is_nothrow_move_constructible_v<int_table>);

        src_table.insert({5, 4});

        expect_holds(src_table, {4, 5});
    }

    TEST_F(constructor_tests, move_constructor__leaves_functions) {
        dynamic_table src_table({1, 2}, 0, few_hash<2>(), std::equal_to<>());
        const dynamic_table dst_table = std::move(src_table);

        src_table.insert({3, 4});

        expect_holds(dst_table, {1, 2});
        expect_holds(src_table, {3, 4});
    }

    TEST_F(constructor_tests, deduction_guides) {
        const std::vector<int> values{1, 2};
        const auto first = values.begin();
        const auto last = values.end();
        const struct few_hash<3> hash;
        const std::equal_to<> equal;
        const std::pmr::polymorphic_allocator<int> alloc;
        using full = hash_table<
            int,
            struct few_hash<3>,
            std::equal_to<>,
            std::pmr::polymorphic_allocator<int>
        >;
        using with_equal =
            hash_table<int, struct few_hash<3>, std::equal_to<>>;
        using pmr_table = containers::pmr::hash_table<int>;
        using pmr_crowded =
            containers::pmr::hash_table<int, struct few_hash<3>>;

        const hash_table a(first, last);
        const hash_table b(first, last, 5);
        const hash_table c(first, last, 5, hash);
        const hash_table d(first, last, 5, hash, equal);
        const hash_table e(first, last, 5, hash, equal, alloc);
        const hash_table f(first, last, alloc);
        const hash_table g(first, last, 5, alloc);
        const hash_table h(first, last, 5, hash, alloc);

        static_assert(std::is_same_v<decltype(a), const int_table>);
        static_assert(std::is_same_v<decltype(b), const int_table>);
        static_assert(std::is_same_v<decltype(c), const crowded_table>);
        static_assert(std::is_same_v<decltype(d), const with_equal>);
        static_assert(std::is_same_v<decltype(e), const full>);
        static_assert(std::is_same_v<decltype(f), const pmr_table>);
        static_assert(std::is_same_v<decltype(g), const pmr_table>);
        static_assert(std::is_same_v<decltype(h), const pmr_crowded>);

        const hash_table i(std::from_range, values);
        const hash_table j(std::from_range, values, 5);
        const hash_table k(std::from_range, values, 5, hash);
        const hash_table l(std::from_range, values, 5, hash, equal);
        const hash_table m(std::from_range, values, 5, hash, equal, alloc);
        const hash_table n(std::from_range, values, alloc);
        const hash_table o(std::from_range, values, 5, alloc);
        const hash_table p(std::from_range, values, 5, hash, alloc);

        static_assert(std::is_same_v<decltype(i), const int_table>);
        static_assert(std::is_same_v<decltype(j), const int_table>);
        static_assert(std::is_same_v<decltype(k), const crowded_table>);
        static_assert(std::is_same_v<decltype(l), const with_equal>);
        static_assert(std::is_same_v<decltype(m), const full>);
        static_assert(std::is_same_v<decltype(n), const pmr_table>);
        static_assert(std::is_same_v<decltype(o), const pmr_table>);
        static_assert(std::is_same_v<decltype(p), const pmr_crowded>);

        const hash_table q{1, 2};
        const hash_table r({1, 2}, 5);
        const hash_table s({1, 2}, 5, hash);
        const hash_table t({1, 2}, 5, hash, equal);
        const hash_table u({1, 2}, 5, hash, equal, alloc);
        const hash_table v({1, 2}, alloc);
        const hash_table w({1, 2}, 5, alloc);
        const hash_table x({1, 2}, 5, hash, alloc);

        static_assert(std::is_same_v<decltype(q), const int_table>);
        static_assert(std::is_same_v<decltype(r), const int_table>);
        static_assert(std::is_same_v<decltype(s), const crowded_table>);
        static_assert(std::is_same_v<decltype(t), const with_equal>);
        static_assert(std::is_same_v<decltype(u), const full>);
        static_assert(std::is_same_v<decltype(v), const pmr_table>);
        static_assert(std::is_same_v<decltype(w), const pmr_table>);
        static_assert(std::is_same_v<decltype(x), const pmr_crowded>);

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto first = std::make_shared<int>(1);
        const auto second = std::make_shared<int>(2);

        {
            const hash_table<std::shared_ptr<int>> table{first, second};

            EXPECT_EQ(first.use_count(), 2);
        }

        EXPECT_EQ(first.use_count(), 1);
        EXPECT_EQ(second.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment) {
        // The two tables hash differently, so the function must be copied.
        const dynamic_table src_table(
            {1, 2, 3},
            0,
            few_hash<2>(),
            std::equal_to<>()
        );
        dynamic_table dst_table(
            {7, 8},
            0,
            std::hash<int>(),
            std::equal_to<>()
        );

        dst_table = src_table;
        dst_table.insert(4);

        expect_holds(dst_table, {1, 2, 3, 4});
        expect_holds(src_table, {1, 2, 3});
        EXPECT_EQ(dst_table.hash_function()(4), 0u);

        const auto& self = dst_table;
        dst_table = self;

        expect_holds(dst_table, {1, 2, 3, 4});
    }

    TEST_F(operator_tests, move_assignment__keeps_nodes) {
        int_table src_table{2, 1, 3};
        int_table dst_table{9};
        const auto it = src_table.find(2);

        dst_table = std::move(src_table);

        EXPECT_EQ(dst_table.find(2), it);
        expect_holds(dst_table, {1, 2, 3});
        expect_holds(src_table, {});
        static_assert(std::is_nothrow_move_assignable_v<int_table>);

        auto& self = dst_table;
        dst_table = std::move(self);

        expect_holds(dst_table, {1, 2, 3});

        src_table.insert(4);

        expect_holds(src_table, {4});
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_table table{1, 2};

        table = {5, 4, 5};

        expect_holds(table, {4, 5});
    }

    TEST_F(operator_tests, equality__ignores_order) {
        int_table large(1'000);
        large.insert({3, 2, 1});

        EXPECT_EQ((int_table{1, 2, 3}), large);
        EXPECT_NE((int_table{1, 2}), (int_table{1, 2, 3}));
        EXPECT_NE((int_table{1, 2}), (int_table{1, 3}));
        EXPECT_EQ(int_table(), int_table(5));
    }

    TEST_F(operator_tests, equality__uses_element_operator) {
        // The key comparison ignores case in the first letter here, but `==`
        // doesn't.
        const auto fold = [](const char c) { return c | 0x20; };
        const auto hash = [=](const std::string& key) {
            return static_cast<std::size_t>(fold(key.front()));
        };
        const auto equal = [=](const std::string& a, const std::string& b) {
            return fold(a.front()) == fold(b.front());
        };
        const hash_table lhs({std::string("a")}, 0, hash, equal);
        const hash_table rhs({std::string("A")}, 0, hash, equal);

        EXPECT_TRUE(lhs.contains("A"));
        EXPECT_FALSE(lhs == rhs);
        EXPECT_TRUE(lhs == lhs);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, observers) {
        const int_table table{1, 2};

        EXPECT_EQ(table.hash_function()(5), std::hash<int>()(5));
        EXPECT_TRUE(table.key_eq()(2, 2));
        EXPECT_GT(table.max_size(), 1'000'000u);
        EXPECT_EQ(table.cbegin(), table.begin());
        EXPECT_EQ(table.cend(), table.end());
    }

    TEST_F(method_tests, insert__reports_whether_inserted) {
        string_table table;
        const std::string value = "b";

        const auto [first, first_inserted] = table.insert(value);
        const auto [second, second_inserted] = table.insert("b");
        const auto [third, third_inserted] = table.insert(std::string("a"));

        EXPECT_TRUE(first_inserted);
        EXPECT_FALSE(second_inserted);
        EXPECT_EQ(second, first);
        EXPECT_TRUE(third_inserted);
        EXPECT_EQ(*third, "a");
        EXPECT_THAT(table, UnorderedElementsAre("a", "b"));
    }

    TEST_F(method_tests, insert__duplicate_keeps_argument) {
        string_table table{"a long enough string to move"};
        std::string value = "a long enough string to move";

        table.insert(std::move(value));
        table.insert(table.begin(), std::move(value));

        EXPECT_EQ(value, "a long enough string to move");
    }

    TEST_F(method_tests, insert__hint) {
        int_table table{1, 2};
        const int value = 3;

        EXPECT_EQ(*table.insert(table.begin(), value), 3);
        EXPECT_EQ(*table.insert(table.end(), 4), 4);
        EXPECT_EQ(table.insert(table.end(), 1), table.find(1));
        expect_holds(table, {1, 2, 3, 4});
    }

    TEST_F(method_tests, insert__own_element) {
        int_table table{1};

        // Growing must not free the element while it is being read.
        for (int i = 2; i <= 100; ++i) {
            table.insert(*table.begin());
            table.insert(i);
        }

        EXPECT_EQ(table.size(), 100u);
    }

    TEST_F(method_tests, insert__ranges) {
        int_table table{5};
        const std::vector<int> values{3, 5, 1};

        table.insert(values.begin(), values.end());
        table.insert({4, 4, 9});
        table.insert_range(std::views::iota(0, 3));

        expect_holds(table, {0, 1, 2, 3, 4, 5, 9});

        // Elements made from another type.
        string_table strings;
        const std::vector<const char*> literals{"b", "a", "b"};
        strings.insert_range(literals);

        EXPECT_THAT(strings, UnorderedElementsAre("a", "b"));
    }

    TEST_F(method_tests, insert__moves_from_range) {
        std::vector<std::unique_ptr<int>> values;
        values.push_back(std::make_unique<int>(1));
        const int* const element = values.front().get();

        const hash_table<std::unique_ptr<int>> table(
            std::from_range,
            values | std::views::as_rvalue
        );

        EXPECT_EQ(table.begin()->get(), element);
    }

    TEST_F(method_tests, emplace) {
        string_table table;

        const auto [it, inserted] = table.emplace(3, 'x');

        EXPECT_EQ(*it, "xxx");
        EXPECT_TRUE(inserted);
        EXPECT_FALSE(table.emplace("xxx").second);
        EXPECT_EQ(*table.emplace_hint(table.begin(), "a"), "a");
        EXPECT_EQ(table.emplace_hint(table.end(), "a"), table.find("a"));
        EXPECT_THAT(table, UnorderedElementsAre("a", "xxx"));
    }

    TEST_F(method_tests, pinned_elements) {
        // Nothing here may need to copy or move an element.
        using pinned_table = hash_table<struct pinned, struct value_hash>;
        pinned_table table;
        for (int value = 0; value < 20; ++value) {
            table.emplace(value);
        }
        table.emplace_hint(table.end(), 20);
        table.erase(table.begin());
        table.insert(table.extract(table.begin()));

        auto moved = std::move(table);
        table = std::move(moved);
        swap(table, moved);
        table.merge(moved);
        table.rehash(500);
        const pinned_table with_allocator(
            std::move(table),
            std::allocator<struct pinned>()
        );

        EXPECT_EQ(with_allocator.size(), 20u);
    }

    TEST_F(method_tests, erase__every_position) {
        // Between them, these erase from every place in a bucket, and empty
        // buckets next to others.
        const std::vector<int> values = shuffled(12);
        for (int erased = 0; erased < 12; ++erased) {
            crowded_table table(std::from_range, values);
            std::vector<int> order(table.begin(), table.end());
            const auto position = std::ranges::find(order, erased);
            const auto offset = position - order.begin();

            const auto it = table.erase(table.find(erased));

            EXPECT_EQ(it, std::next(table.begin(), offset));
            order.erase(position);
            EXPECT_TRUE(std::ranges::equal(table, order));
            std::ranges::sort(order);
            expect_holds(table, order);
        }
    }

    TEST_F(method_tests, erase__every_range) {
        const std::vector<int> values = shuffled(9);
        for (int first = 0; first <= 9; ++first) {
            for (int last = first; last <= 9; ++last) {
                crowded_table table(std::from_range, values);
                std::vector<int> order(table.begin(), table.end());

                const auto it = table.erase(
                    std::next(table.begin(), first),
                    std::next(table.begin(), last)
                );

                EXPECT_EQ(it, std::next(table.begin(), first));
                order.erase(order.begin() + first, order.begin() + last);
                EXPECT_TRUE(std::ranges::equal(table, order));
                std::ranges::sort(order);
                expect_holds(table, order);
            }
        }
    }

    TEST_F(method_tests, erase__keeps_other_iterators) {
        int_table table(std::from_range, shuffled(100));
        std::vector<int_table::iterator> kept;
        for (int i = 1; i < 100; i += 2) {
            kept.push_back(table.find(i));
        }

        for (int i = 0; i < 100; i += 2) {
            EXPECT_EQ(table.erase(i), 1u);
        }

        for (int i = 0; i < 50; ++i) {
            EXPECT_EQ(*kept.at(static_cast<std::size_t>(i)), 2 * i + 1);
        }
        EXPECT_EQ(table.size(), 50u);
    }

    TEST_F(method_tests, erase__key) {
        int_table table{1, 2, 3};

        EXPECT_EQ(table.erase(4), 0u);
        EXPECT_EQ(table.erase(2), 1u);
        expect_holds(table, {1, 3});

        // The key may be the element itself.
        EXPECT_EQ(table.erase(*table.begin()), 1u);
        EXPECT_EQ(table.erase(*table.begin()), 1u);
        expect_holds(table, {});
        EXPECT_EQ(table.erase(1), 0u);
    }

    TEST_F(method_tests, clear) {
        int_table table(std::from_range, shuffled(100));
        const std::size_t old_count = table.bucket_count();

        table.clear();
        table.clear();

        expect_holds(table, {});
        EXPECT_EQ(table.bucket_count(), old_count);

        table.insert(1);

        expect_holds(table, {1});
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        dynamic_table lhs({1, 2}, 0, few_hash<2>(), std::equal_to<>());
        dynamic_table rhs({3, 4, 5}, 0, few_hash<3>(), std::equal_to<>());
        rhs.max_load_factor(2.0F);
        const auto it = lhs.find(1);

        lhs.swap(rhs);
        lhs.insert(6);
        rhs.insert(0);

        EXPECT_EQ(rhs.find(1), it);
        EXPECT_EQ(lhs.max_load_factor(), 2.0F);
        EXPECT_EQ(rhs.max_load_factor(), 1.0F);
        expect_holds(lhs, {3, 4, 5, 6});
        expect_holds(rhs, {0, 1, 2});

        dynamic_table empty;
        empty.swap(rhs);

        expect_holds(rhs, {});
        expect_holds(empty, {0, 1, 2});

        empty.swap(empty);

        expect_holds(empty, {0, 1, 2});
        static_assert(std::is_nothrow_swappable_v<int_table>);
    }

    // ── Lookup Tests ────────────────────────────────────────────────────────
    TEST_F(lookup_tests, finds_only_its_keys) {
        crowded_table table;
        for (const int value : shuffled(50)) {
            table.insert(value * 2);
        }

        for (int key = 0; key <= 100; ++key) {
            const bool here = key % 2 == 0 && key < 100;
            const auto it = table.find(key);
            const auto [first, last] = table.equal_range(key);

            EXPECT_EQ(it != table.end(), here);
            EXPECT_EQ(table.contains(key), here);
            EXPECT_EQ(table.count(key), here ? 1u : 0u);
            EXPECT_EQ(first, it);
            EXPECT_EQ(std::distance(first, last), here ? 1 : 0);
            if (here) {
                EXPECT_EQ(*it, key);
            }
        }
    }

    TEST_F(lookup_tests, empty_table) {
        // Both without buckets and with some.
        for (const std::size_t count : {0u, 10u}) {
            const int_table table(count);

            EXPECT_EQ(table.find(1), table.end());
            EXPECT_FALSE(table.contains(1));
            EXPECT_EQ(table.count(1), 0u);
            EXPECT_EQ(table.equal_range(1).first, table.end());
            EXPECT_EQ(table.equal_range(1).second, table.end());
        }
    }

    TEST_F(lookup_tests, compares_few_keys) {
        struct call_limit hash_limit;
        struct call_limit equal_limit;
        counted_table table(
            0,
            counting_hash{&hash_limit},
            counting_equal{&equal_limit}
        );
        for (int i = 0; i < 1'000; ++i) {
            table.insert(i);
        }

        // Rehashing uses the hashes it has, and unequal hashes tell keys
        // apart.
        EXPECT_EQ(hash_limit.calls, 1'000);
        EXPECT_EQ(equal_limit.calls, 0);

        EXPECT_TRUE(table.contains(5));
        EXPECT_EQ(equal_limit.calls, 1);
        EXPECT_FALSE(table.contains(-5));
        EXPECT_EQ(equal_limit.calls, 1);
    }

    TEST_F(lookup_tests, transparent__makes_no_key) {
        text_table table;
        table.emplace("a");
        table.emplace("b");
        text::made = 0;

        const std::string_view key = "b";
        const text_table& view = table;

        EXPECT_EQ(view.find(key)->value, "b");
        EXPECT_TRUE(view.contains(key));
        EXPECT_EQ(view.count(key), 1u);
        EXPECT_EQ(view.equal_range(key).first, view.find(key));
        EXPECT_EQ(view.bucket(key), view.bucket(*view.find(key)));
        EXPECT_FALSE(table.insert(key).second);
        EXPECT_EQ(table.insert(table.begin(), key), table.find(key));
        EXPECT_EQ(table.erase(key), 1u);
        EXPECT_EQ(table.erase(key), 0u);
        EXPECT_FALSE(table.extract(key));
        EXPECT_EQ(table.extract(std::string_view("a")).value().value, "a");
        EXPECT_EQ(text::made, 0);

        // Inserting makes the one element it needs.
        EXPECT_TRUE(table.insert(key).second);
        EXPECT_EQ(
            table.insert(table.end(), std::string_view("c"))->value,
            "c"
        );
        EXPECT_EQ(text::made, 2);
    }

    TEST_F(lookup_tests, transparent__needs_both_functions) {
        const auto can_find = []<typename Table>(const Table& table) {
            return requires { table.find(std::string_view("a")); };
        };
        const hash_table<struct text, struct text_hash, std::equal_to<>> both;
        const hash_table<
            struct text,
            struct value_hash,
            struct text_equal
        > only_equal;

        EXPECT_TRUE(can_find(both));
        EXPECT_FALSE(can_find(only_equal));
    }

    TEST_F(lookup_tests, transparent__iterators_stay_iterators) {
        using table_type =
            hash_table<int, struct transparent_hash, std::equal_to<>>;
        table_type table{1, 2, 3, 4};
        table_type other;

        // Neither the iterators nor the pair of them are taken as keys.
        other.insert(table.begin(), table.end());
        auto it = table.begin();
        table.erase(it);
        std::ignore = table.extract(table.begin());

        EXPECT_EQ(table.size(), 2u);
        expect_holds(other, {1, 2, 3, 4});
    }

    // ── Bucket Tests ────────────────────────────────────────────────────────
    TEST_F(bucket_tests, load_factor__stays_below_max) {
        for (const float factor : {0.1F, 0.75F, 1.0F, 5.0F}) {
            int_table table;
            table.max_load_factor(factor);
            for (int i = 0; i < 500; ++i) {
                table.insert(i);
                ASSERT_LE(table.load_factor(), factor);
            }

            EXPECT_GT(table.load_factor(), factor / 4);
            EXPECT_FLOAT_EQ(
                table.load_factor(),
                500.0F / static_cast<float>(table.bucket_count())
            );
        }
    }

    TEST_F(bucket_tests, max_load_factor__lowered) {
        int_table table(std::from_range, shuffled(100));

        table.max_load_factor(0.25F);
        table.insert(100);

        EXPECT_GE(table.bucket_count(), 404u);
        EXPECT_EQ(table.size(), 101u);

        table.max_load_factor(std::numeric_limits<float>::infinity());
        table.rehash(0);

        EXPECT_EQ(table.bucket_count(), 2u);
        EXPECT_EQ(table.bucket_size(0) + table.bucket_size(1), 101u);
        EXPECT_TRUE(table.contains(100));
    }

    TEST_F(bucket_tests, rehash) {
        int_table table{1, 2, 3};
        const auto it = table.find(2);

        table.rehash(1'000);

        EXPECT_GE(table.bucket_count(), 1'000u);
        EXPECT_EQ(table.find(2), it);
        expect_holds(table, {1, 2, 3});

        // As few as will do.
        table.rehash(0);

        EXPECT_EQ(table.bucket_count(), 4u);
        expect_holds(table, {1, 2, 3});

        table.clear();
        table.rehash(0);

        EXPECT_EQ(table.bucket_count(), 0u);

        table.rehash(1);

        EXPECT_GE(table.bucket_count(), 1u);
        table.insert(1);
        expect_holds(table, {1});
    }

    TEST_F(bucket_tests, reserve__prevents_rehashing) {
        for (const float factor : {0.3F, 1.0F, 4.0F}) {
            struct allocation_stats stats;
            fixed_table table(fixed(&stats, 1));
            table.max_load_factor(factor);
            table.reserve(1'000);
            const std::size_t old_count = table.bucket_count();

            table.insert_range(shuffled(1'000));

            EXPECT_EQ(table.bucket_count(), old_count);
            EXPECT_EQ(stats.allocations, 1'001);
        }
    }

    TEST_F(bucket_tests, too_many_buckets) {
        constexpr std::size_t largest =
            std::numeric_limits<std::size_t>::max();
        int_table table{1, 2};

        EXPECT_THROW(table.rehash(largest), std::length_error);
        EXPECT_THROW(
            table.rehash(table.max_bucket_count() + 1),
            std::length_error
        );
        EXPECT_THROW(table.reserve(largest), std::length_error);
        EXPECT_THROW(std::ignore = int_table(largest), std::length_error);
        expect_holds(table, {1, 2});

        table.max_load_factor(std::numeric_limits<float>::denorm_min());

        EXPECT_THROW(table.insert(3), std::length_error);
        EXPECT_EQ(sorted(table), (std::vector{1, 2}));
    }

    TEST_F(bucket_tests, large_table) {
        constexpr int size = 1'000'000;
        const int_table table(std::from_range, std::views::iota(0, size));
        int_table copy = table;

        EXPECT_TRUE(copy == table);
        EXPECT_EQ(*table.find(size - 1), size - 1);
        EXPECT_EQ(
            containers::erase_if(copy, [](const int i) { return i % 2 == 0; }),
            500'000u
        );
        EXPECT_FALSE(copy.contains(2));
        EXPECT_TRUE(copy.contains(3));

        copy.clear();

        EXPECT_EQ(copy.begin(), copy.end());
    }

    // ── Node Handle Tests ───────────────────────────────────────────────────
    TEST_F(node_handle_tests, extract_and_insert__keep_element) {
        int_table table{2, 1, 3};
        const int* const element = &*table.find(1);

        auto node = table.extract(table.find(1));

        EXPECT_EQ(&node.value(), element);
        expect_holds(table, {2, 3});

        // The new value has another hash.
        node.value() = 9;
        const auto [position, inserted, rest] = table.insert(std::move(node));

        EXPECT_TRUE(inserted);
        EXPECT_EQ(&*position, element);
        EXPECT_TRUE(rest.empty());
        EXPECT_TRUE(node.empty());
        expect_holds(table, {2, 3, 9});
    }

    TEST_F(node_handle_tests, insert__duplicate_or_empty) {
        int_table table{1, 2};
        int_table other{2};

        auto result = table.insert(other.extract(2));

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, table.find(2));
        EXPECT_EQ(result.node.value(), 2);

        result = table.insert(int_table::node_type());

        EXPECT_FALSE(result.inserted);
        EXPECT_EQ(result.position, table.end());
        EXPECT_TRUE(result.node.empty());
        EXPECT_TRUE(table.extract(7).empty());
    }

    TEST_F(node_handle_tests, insert__hint) {
        int_table table{1, 3};
        int_table other{2, 3};
        auto unique = other.extract(2);
        auto duplicate = other.extract(3);

        EXPECT_EQ(*table.insert(table.find(3), std::move(unique)), 2);
        EXPECT_EQ(
            table.insert(table.end(), std::move(duplicate)),
            table.find(3)
        );
        EXPECT_TRUE(unique.empty());
        EXPECT_EQ(duplicate.value(), 3);
        EXPECT_EQ(
            table.insert(table.begin(), int_table::node_type()),
            table.end()
        );
        expect_holds(table, {1, 2, 3});
    }

    TEST_F(node_handle_tests, merge__other_hash) {
        int_table table{1, 3, 5};
        crowded_table source{1, 2, 5, 6};
        const auto it = source.find(6);

        table.merge(source);

        expect_holds(table, {1, 2, 3, 5, 6});
        expect_holds(source, {1, 5});
        EXPECT_EQ(table.find(6), it);

        table.merge(crowded_table{9, 0});
        table.merge(table);

        expect_holds(table, {0, 1, 2, 3, 5, 6, 9});

        int_table empty;
        empty.merge(table);

        expect_holds(empty, {0, 1, 2, 3, 5, 6, 9});
        expect_holds(table, {});
    }

    // ── Allocator Tests ─────────────────────────────────────────────────────
    TEST_F(allocator_tests, copy_constructor__selects_allocator) {
        struct allocation_stats stats;
        const fixed_table table({1, 2}, fixed(&stats, 1));

        const fixed_table copy = table;
        const fixed_table with_allocator(table, fixed(&stats, 5));

        EXPECT_EQ(copy.get_allocator().id, 101);
        EXPECT_EQ(with_allocator.get_allocator().id, 5);
        expect_holds(with_allocator, {1, 2});
    }

    TEST_F(allocator_tests, move_constructor__equal_and_unequal) {
        struct allocation_stats stats;
        fixed_table table({2, 1}, fixed(&stats, 1));
        const auto it = table.find(1);

        fixed_table equal(std::move(table), fixed(&stats, 1));

        EXPECT_EQ(equal.find(1), it);
        expect_holds(table, {});

        const fixed_table unequal(std::move(equal), fixed(&stats, 2));

        EXPECT_NE(unequal.find(1), it);
        expect_holds(unequal, {1, 2});
        expect_holds(equal, {});
    }

    TEST_F(allocator_tests, assignment__propagates) {
        struct allocation_stats stats;

        {
            propagating_table src_table({1, 2}, propagating(&stats, 1));
            propagating_table dst_table({7, 8, 9}, propagating(&stats, 2));

            dst_table = src_table;

            EXPECT_EQ(dst_table.get_allocator().id, 1);
            expect_holds(dst_table, {1, 2});

            propagating_table moved_to({9}, propagating(&stats, 3));
            const auto it = src_table.find(1);
            moved_to = std::move(src_table);

            EXPECT_EQ(moved_to.get_allocator().id, 1);
            EXPECT_EQ(moved_to.find(1), it);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, assignment__keeps_allocator) {
        struct allocation_stats stats;

        {
            fixed_table src_table({1, 2}, fixed(&stats, 1));
            fixed_table equal({9}, fixed(&stats, 1));
            fixed_table unequal({9}, fixed(&stats, 2));
            const auto it = src_table.find(1);

            unequal = src_table;

            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {1, 2});

            equal = std::move(src_table);

            EXPECT_EQ(equal.find(1), it);

            unequal = std::move(equal);

            EXPECT_NE(unequal.find(1), it);
            EXPECT_EQ(unequal.get_allocator().id, 2);
            expect_holds(unequal, {1, 2});
            expect_holds(equal, {});
            static_assert(!std::is_nothrow_move_assignable_v<fixed_table>);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        propagating_table lhs({1}, propagating(&stats, 1));
        propagating_table rhs({2}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        expect_holds(lhs, {2});
    }

    TEST_F(allocator_tests, polymorphic__reaches_elements) {
        std::pmr::monotonic_buffer_resource resource;
        containers::pmr::hash_table<std::pmr::string> table(&resource);

        table.emplace("a string too long for the small buffer");
        table.insert("b");
        table.insert(table.end(), "c");

        for (const std::pmr::string& element : table) {
            EXPECT_EQ(element.get_allocator().resource(), &resource);
        }

        // `polymorphic_allocator` can't be assigned, which copying mustn't
        // need.
        containers::pmr::hash_table<std::pmr::string> copy;
        copy = table;

        EXPECT_EQ(copy, table);
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            fixed_table table(fixed(&stats, 1));
            table.insert_range(shuffled(100));
            table.emplace(5);
            table.emplace_hint(table.begin(), 500);
            table.erase(table.begin());
            table.erase(table.begin(), std::next(table.begin(), 10));
            std::ignore = table.extract(table.begin());
            table.insert(table.extract(table.begin()));
            table.rehash(1'000);
            fixed_table other({1000, 60}, fixed(&stats, 1));
            table.merge(other);
            fixed_table copy(table, fixed(&stats, 3));
            copy = table;
            copy = {1, 2, 3};
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    TEST_F(allocator_tests, insert__duplicate_allocates_nothing) {
        struct allocation_stats stats;
        fixed_table table({1, 2}, fixed(&stats, 1));
        const std::vector<int> values{1, 2};
        const int old_allocations = stats.allocations;

        table.insert(1);
        table.insert(table.begin(), 2);
        table.insert_range(values);

        EXPECT_EQ(stats.allocations, old_allocations);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, inserting__leaves_table_unchanged) {
        throwing::countdown = -1;
        hash_table<struct throwing, struct value_hash> table{2, 1};
        const struct throwing value(5);
        const int live = throwing::live;

        const auto expect_unchanged = [&](auto&& insert) {
            throwing::countdown = 1;
            EXPECT_THROW(insert(), std::runtime_error);
            throwing::countdown = -1;
            EXPECT_THAT(table, UnorderedElementsAre(1, 2));
            EXPECT_EQ(throwing::live, live);
        };

        expect_unchanged([&] { table.insert(value); });
        expect_unchanged([&] { table.insert(table.end(), value); });
        expect_unchanged([&] { table.emplace(value); });
        expect_unchanged([&] { table.emplace_hint(table.begin(), value); });
    }

    TEST_F(exception_tests, growing__leaves_table_unchanged) {
        // Too small for all the elements, and for the buckets they need.
        std::array<std::byte, 1'000> buffer;
        std::pmr::monotonic_buffer_resource resource(
            buffer.data(),
            buffer.size(),
            std::pmr::null_memory_resource()
        );
        containers::pmr::hash_table<int> table(&resource);

        int inserted = 0;
        EXPECT_THROW(
            for (int i = 0; i < 1'000; ++i) {
                table.insert(i);
                ++inserted;
            },
            std::bad_alloc
        );

        std::vector<int> expected(static_cast<std::size_t>(inserted));
        std::iota(expected.begin(), expected.end(), 0);
        EXPECT_GT(inserted, 0);
        expect_holds(table, expected);
        EXPECT_THROW(table.rehash(10'000), std::bad_alloc);
        expect_holds(table, expected);
    }

    TEST_F(exception_tests, copying__leaks_nothing) {
        throwing::countdown = -1;
        const hash_table<struct throwing, struct value_hash> table{
            4, 2, 6, 1, 3, 5, 7
        };
        hash_table<struct throwing, struct value_hash> other{8, 9};
        const int live = throwing::live;

        for (int fail_at = 1; fail_at <= 7; ++fail_at) {
            throwing::countdown = fail_at;
            EXPECT_THROW(auto copy = table, std::runtime_error);

            throwing::countdown = fail_at;
            EXPECT_THROW(other = table, std::runtime_error);

            throwing::countdown = -1;
            EXPECT_EQ(throwing::live, live);
            EXPECT_THAT(other, UnorderedElementsAre(8, 9));
        }
    }

    TEST_F(exception_tests, moving_elements__leaves_source_valid) {
        using throwing_table = hash_table<
            struct throwing,
            struct value_hash,
            std::equal_to<struct throwing>,
            struct test_allocator<struct throwing, false>
        >;

        throwing::countdown = -1;
        struct allocation_stats stats;
        const int live = throwing::live;

        {
            throwing_table src_table({2, 1, 3}, {&stats, 1});

            throwing::countdown = 2;

            EXPECT_THROW(
                throwing_table(
                    std::move(src_table),
                    test_allocator<struct throwing, false>(&stats, 2)
                ),
                std::runtime_error
            );
            throwing::countdown = -1;
            EXPECT_TRUE(src_table.empty());
            EXPECT_EQ(throwing::live, live);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(exception_tests, functions__throw) {
        using table_type = hash_table<
            int,
            struct counting_hash,
            struct counting_equal,
            fixed
        >;

        for (int fail_at = 1; fail_at <= 6; ++fail_at) {
            struct call_limit limit;
            struct allocation_stats stats;

            {
                table_type table(
                    {4, 2, 6},
                    0,
                    counting_hash{&limit},
                    counting_equal{&limit},
                    fixed(&stats, 1)
                );
                table_type source(
                    {1, 2, 3, 4},
                    0,
                    counting_hash{&limit},
                    counting_equal{&limit},
                    fixed(&stats, 1)
                );

                // Each of these calls the two functions once each.
                limit.countdown = 1 + fail_at % 2;
                EXPECT_THROW(table.insert(4), std::runtime_error);
                limit.countdown = 1 + fail_at % 2;
                EXPECT_THROW(table.emplace(4), std::runtime_error);
                limit.countdown = 1 + fail_at % 2;
                EXPECT_THROW(table.erase(4), std::runtime_error);
                limit.countdown = -1;
                expect_holds(table, {2, 4, 6});

                // Four hashes, and two comparisons. Every element stays in
                // one table or the other.
                limit.countdown = fail_at;
                EXPECT_THROW(table.merge(source), std::runtime_error);
                limit.countdown = -1;
                EXPECT_EQ(table.size() + source.size(), 7u);
                expect_holds(table, sorted(table));
                expect_holds(source, sorted(source));
            }

            EXPECT_EQ(stats.live, 0);
        }
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, builds_at_compile_time) {
        static_assert([] {
            crowded_table table{5, 3, 8, 4};
            table.insert(1);
            table.emplace(9);
            table.erase(5);
            crowded_table copy = table;
            copy.insert_range(std::views::iota(0, 12));
            copy.erase(copy.begin());
            copy.erase(copy.begin(), std::next(copy.begin(), 3));
            copy.rehash(100);
            return table == crowded_table{1, 3, 4, 8, 9} &&
                copy.size() == 8 &&
                copy != table &&
                table.contains(4) &&
                !table.contains(5) &&
                table.bucket_size(table.bucket(1)) >= 2 &&
                *table.begin(table.bucket(8)) == 8 &&
                table.load_factor() <= 1.0F;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, moves_nodes_at_compile_time) {
        static_assert([] {
            crowded_table table{2, 4};
            hash_table<int, struct few_hash<100>> source{1, 2, 3};
            table.merge(source);
            auto node = table.extract(4);
            node.value() = 0;
            table.insert(std::move(node));
            crowded_table other = std::move(table);
            swap(table, other);
            return table == crowded_table{0, 1, 2, 3} &&
                source.size() == 1 &&
                other.empty();
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, erases_own_element_at_compile_time) {
        // A constant expression can't leak or read freed memory, so this also
        // checks that erasing by reference to an element is safe.
        static_assert([] {
            crowded_table table{1, 2, 3};
            table.insert(*table.begin());
            while (!table.empty()) {
                table.erase(*table.begin());
            }
            return table.begin() == table.end();
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase_if__removes_matching) {
        int_table table(std::from_range, shuffled(10));

        EXPECT_EQ(
            containers::erase_if(
                table,
                [](const int x) { return x % 2 == 0; }
            ),
            5u
        );
        expect_holds(table, {1, 3, 5, 7, 9});
    }

    TEST_F(function_tests, interface__matches_std) {
        // Runs the same calls on both containers, so this fails to compile,
        // or gives different results, wherever the two interfaces differ. The
        // order of the elements may differ, so nothing depends on it.
        const auto exercise = [](auto table) {
            std::vector<long> log;
            const auto note = [&](const auto value) {
                log.push_back(static_cast<long>(value));
            };

            std::mt19937 random(1);
            for (int step = 0; step < 20'000; ++step) {
                const int value = static_cast<int>(random() % 60);

                auto other = table;
                switch (random() % 13) {
                case 0:
                case 1: note(table.insert(value).second); break;
                case 2: note(table.emplace(value).second); break;
                case 3: note(*table.insert(table.begin(), value)); break;
                case 4: note(*table.emplace_hint(table.end(), value)); break;
                case 5: table.insert({value, value + 7, value + 13}); break;
                case 6: note(table.erase(value)); break;
                case 7:
                    if (const auto it = table.find(value); it != table.end()) {
                        const auto next = std::next(it);
                        note(table.erase(it) == next);
                    }
                    break;
                case 8:
                    if (table.size() > 40) {
                        table.erase(table.begin(), table.end());
                    }
                    break;
                case 9:
                    if (auto node = table.extract(value)) {
                        node.value() += 1;
                        const auto result = table.insert(std::move(node));
                        note(result.inserted);
                        note(*result.position);
                    }
                    break;
                case 10:
                    other.erase(value);
                    other.insert({value + 1, value + 2});
                    table.merge(other);
                    note(other.size());
                    break;
                case 11:
                    other.insert(value);
                    table.swap(other);
                    note(table == other);
                    break;
                case 12:
                    table.max_load_factor(
                        static_cast<float>(value + 10) / 20.0F
                    );
                    table.rehash(static_cast<std::size_t>(value));
                    table.reserve(static_cast<std::size_t>(value));
                    note(
                        table.load_factor() <= table.max_load_factor()
                    );
                    note(table.bucket_count() <= table.max_bucket_count());
                    break;
                }

                note(table.size());
                std::size_t in_buckets = 0;
                for (std::size_t n = 0; n < table.bucket_count(); ++n) {
                    in_buckets += table.bucket_size(n);
                }
                note(in_buckets);
                for (const int element : sorted(table)) {
                    note(element);
                    note(table.count(element));
                }
                note(-1000);
            }
            return log;
        };

        // Not `EXPECT_EQ`, which takes minutes to print logs this long.
        EXPECT_TRUE(
            exercise(int_table{1, 2}) == exercise(std::unordered_set{1, 2})
        );
        EXPECT_TRUE(
            exercise(crowded_table{1, 2}) ==
            exercise(std::unordered_set<int, struct few_hash<3>>{1, 2})
        );
    }
} // namespace containers::hash_table_testing
