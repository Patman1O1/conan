// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <deque>
#include <forward_list>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <memory_resource>
#include <random>
#include <ranges>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include <containers/circular_vector.hpp>

namespace containers::circular_vector_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::circular_vector;
    using ::testing::ElementsAre;
    using ::testing::ElementsAreArray;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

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

            // A copied vector gets an allocator with an id 100 higher, so
            // tests can see this was called.
            [[nodiscard]]
            auto select_on_container_copy_construction() const
                -> struct test_allocator {
                return test_allocator(this->stats, this->id + 100);
            }
        };

        // ── `struct throwing` Definition ────────────────────────────────────
        // Copies, moves and assignments count down `countdown`, and the one
        // that reaches 0 throws. Its move constructor may throw, so a vector
        // copies it when growing. `live` counts objects not yet destroyed.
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

        // ── `struct counted_moves` Definition ───────────────────────────────
        // Counts copies; its moves can't throw, so a vector moves it when
        // growing and never copies it.
        struct counted_moves {
            // ── Fields ──────────────────────────────────────────────────────
            static inline int copies = 0;

            int value;

            // ── Constructors ────────────────────────────────────────────────
            counted_moves(const int value) noexcept : value(value) {}

            counted_moves(const struct counted_moves& other) noexcept
                : value(other.value) {
                ++copies;
            }

            counted_moves(struct counted_moves&&) noexcept = default;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct counted_moves&
            ) -> struct counted_moves& = default;

            auto operator=(
                struct counted_moves&&
            ) noexcept -> struct counted_moves& = default;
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

        // ── `struct immovable` Definition ───────────────────────────────────
        // Can't be copied or moved.
        struct immovable {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 5;

            // ── Constructors ────────────────────────────────────────────────
            immovable() = default;

            immovable(const int value) noexcept : value(value) {}

            immovable(const struct immovable&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct immovable&)
                -> struct immovable& = delete;
        };

        // ── `struct unassignable` Definition ────────────────────────────────
        // Can be copied, but not assigned to.
        struct unassignable {
            // ── Fields ──────────────────────────────────────────────────────
            const int value;
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a vector of itself while still incomplete, as `std::vector`
        // allows.
        struct tree {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            circular_vector<struct tree> children;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_vector = circular_vector<int>;

        using string_vector = circular_vector<std::string>;

        using move_only_vector = circular_vector<std::unique_ptr<int>>;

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

        // An element that stands for `n`.
        template<typename T>
        [[nodiscard]]
        constexpr auto element_of(const int n) -> T {
            if constexpr (std::is_same_v<T, std::string>) {
                return std::to_string(n);
            } else {
                return T(n);
            }
        }

        // A vector of `values` with `cap` slots, the first element in slot
        // `start`, so that tests can make the elements wrap.
        template<typename T>
        [[nodiscard]]
        constexpr auto starting_at(
            const std::size_t start,
            const std::size_t cap,
            const std::vector<T>& values
        ) -> circular_vector<T> {
            circular_vector<T> result;
            result.reserve(cap);
            for (std::size_t i = 0; i < start; ++i) {
                result.push_back(element_of<T>(0));
                result.pop_front();
            }
            result.append_range(values);
            return result;
        }

        // Calls `check(make, n)` for every way that `n` elements, 1 to `n`,
        // can lie in a buffer of up to 6 slots. Each `make()` returns a new
        // vector laid out that way.
        template<typename T, typename Check>
        void for_each_layout(Check&& check) {
            for (std::size_t cap = 1; cap <= 6; ++cap) {
                for (std::size_t n = 0; n <= cap; ++n) {
                    std::vector<T> values;
                    for (std::size_t i = 0; i < n; ++i) {
                        values.push_back(
                            element_of<T>(static_cast<int>(i) + 1)
                        );
                    }
                    for (std::size_t start = 0; start < cap; ++start) {
                        SCOPED_TRACE(
                            ::testing::Message()
                            << "cap " << cap << ", n " << n
                            << ", start " << start
                        );
                        check(
                            [&] { return starting_at(start, cap, values); },
                            n
                        );
                    }
                }
            }
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, value_and_allocator_types) {
        static_assert(std::is_same_v<int_vector::value_type, int>);
        static_assert(
            std::is_same_v<int_vector::allocator_type, std::allocator<int>>
        );
        static_assert(
            std::is_same_v<circular_vector<int, fixed>::allocator_type, fixed>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, size_and_difference_types) {
        static_assert(std::is_same_v<int_vector::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_vector::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reference_and_pointer_types) {
        static_assert(std::is_same_v<int_vector::reference, int&>);
        static_assert(
            std::is_same_v<int_vector::const_reference, const int&>
        );
        static_assert(std::is_same_v<int_vector::pointer, int*>);
        static_assert(std::is_same_v<int_vector::const_pointer, const int*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, iterators_are_random_access) {
        static_assert(std::ranges::random_access_range<int_vector>);
        static_assert(std::ranges::random_access_range<const int_vector>);
        static_assert(std::ranges::common_range<int_vector>);
        static_assert(!std::ranges::contiguous_range<int_vector>);
        static_assert(std::ranges::sized_range<const int_vector>);
        static_assert(
            std::is_same_v<
                int_vector::reverse_iterator,
                std::reverse_iterator<int_vector::iterator>
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pmr_alias) {
        static_assert(
            std::is_same_v<
                containers::pmr::circular_vector<int>,
                circular_vector<int, std::pmr::polymorphic_allocator<int>>
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_vector vec;

        EXPECT_TRUE(vec.empty());
        EXPECT_EQ(vec.size(), 0u);
        EXPECT_EQ(vec.capacity(), 0u);
        EXPECT_EQ(vec.begin(), vec.end());
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<int_vector>);

        SUCCEED();
    }

    TEST_F(constructor_tests, allocator_constructor__keeps_allocator) {
        struct allocation_stats stats;
        const circular_vector<int, fixed> vec(fixed(&stats, 7));

        EXPECT_EQ(vec.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 0);
    }

    TEST_F(constructor_tests, count_constructor__value_initializes) {
        const int_vector vec(4);

        EXPECT_THAT(vec, ElementsAre(0, 0, 0, 0));
        EXPECT_EQ(vec.capacity(), 4u);
    }

    TEST_F(constructor_tests, count_constructor__is_explicit) {
        static_assert(!std::is_convertible_v<std::size_t, int_vector>);

        SUCCEED();
    }

    TEST_F(constructor_tests, count_value_constructor__copies_value) {
        const string_vector vec(3, "x");

        EXPECT_THAT(vec, ElementsAre("x", "x", "x"));
    }

    TEST_F(constructor_tests, count_value_constructor__not_iterators) {
        // Two ints are a count and a value, not an iterator pair.
        const int_vector vec(3, 7);

        EXPECT_THAT(vec, ElementsAre(7, 7, 7));
    }

    TEST_F(constructor_tests, iterator_constructor__forward) {
        const std::list<int> values{1, 2, 3};

        const int_vector vec(values.begin(), values.end());

        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(vec.capacity(), 3u);
    }

    TEST_F(constructor_tests, iterator_constructor__input) {
        auto input = input_of("4 5 6");

        const int_vector vec{
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        };

        EXPECT_THAT(vec, ElementsAre(4, 5, 6));
    }

    TEST_F(constructor_tests, initializer_list_constructor) {
        const int_vector vec{3, 1, 2};

        EXPECT_THAT(vec, ElementsAre(3, 1, 2));
        EXPECT_EQ(int_vector{5}.size(), 1u);
    }

    TEST_F(constructor_tests, from_range_constructor) {
        const int_vector from_list(std::from_range, std::list<int>{1, 2});
        const int_vector from_view(
            std::from_range,
            std::views::iota(0, 4) | std::views::filter([](int x) {
                return x % 2 == 0;
            })
        );

        EXPECT_THAT(from_list, ElementsAre(1, 2));
        EXPECT_THAT(from_view, ElementsAre(0, 2));
    }

    TEST_F(constructor_tests, copy_constructor__copies) {
        int_vector src_vec{1, 2, 3};
        src_vec.reserve(10);

        const int_vector dst_vec = src_vec;

        EXPECT_EQ(dst_vec, src_vec);
        EXPECT_NE(&dst_vec.front(), &src_vec.front());
        EXPECT_EQ(dst_vec.capacity(), 3u);
    }

    TEST_F(constructor_tests, copy_constructor__selects_allocator) {
        struct allocation_stats stats;
        const circular_vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));

        const circular_vector<int, fixed> dst_vec = src_vec;

        EXPECT_EQ(dst_vec.get_allocator().id, 101);
    }

    TEST_F(constructor_tests, copy_constructor__with_allocator) {
        struct allocation_stats stats;
        const circular_vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));

        const circular_vector<int, fixed> dst_vec(src_vec, fixed(&stats, 2));

        EXPECT_EQ(dst_vec.get_allocator().id, 2);
        EXPECT_THAT(dst_vec, ElementsAre(1, 2));
    }

    TEST_F(constructor_tests, move_constructor__steals_buffer) {
        int_vector src_vec{1, 2, 3};
        const int* const data = &src_vec.front();

        const int_vector dst_vec = std::move(src_vec);

        EXPECT_EQ(&dst_vec.front(), data);
        EXPECT_THAT(dst_vec, ElementsAre(1, 2, 3));
        EXPECT_TRUE(src_vec.empty());
        EXPECT_EQ(src_vec.capacity(), 0u);
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<int_vector>);
        static_assert(
            std::is_nothrow_move_constructible_v<circular_vector<int, fixed>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__equal_allocator_steals) {
        struct allocation_stats stats;
        circular_vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));
        const int* const data = &src_vec.front();

        const circular_vector<int, fixed> dst_vec(
            std::move(src_vec),
            fixed(&stats, 1)
        );

        EXPECT_EQ(&dst_vec.front(), data);
        EXPECT_TRUE(src_vec.empty());
    }

    TEST_F(constructor_tests, move_constructor__unequal_allocator_moves) {
        struct allocation_stats stats;
        circular_vector<std::string, fixed_string> src_vec(
            {"a", "b"},
            fixed_string(&stats, 1)
        );

        const circular_vector<std::string, fixed_string> dst_vec(
            std::move(src_vec),
            fixed_string(&stats, 2)
        );

        EXPECT_THAT(dst_vec, ElementsAre("a", "b"));
        EXPECT_NE(&dst_vec.front(), &src_vec.front());
        EXPECT_EQ(src_vec.size(), 2u);
        EXPECT_EQ(dst_vec.get_allocator().id, 2);
    }

    TEST_F(constructor_tests, deduction_guides) {
        const std::list<double> values{1.0, 2.0};
        const circular_vector from_iterators(values.begin(), values.end());
        const circular_vector from_range(std::from_range, values);
        const circular_vector from_list{1, 2, 3};

        static_assert(
            std::is_same_v<
                decltype(from_iterators),
                const circular_vector<double>
            >
        );
        static_assert(
            std::is_same_v<decltype(from_range), const circular_vector<double>>
        );
        static_assert(
            std::is_same_v<decltype(from_list), const circular_vector<int>>
        );
        SUCCEED();
    }

    TEST_F(constructor_tests, never_move_or_assign_elements) {
        const circular_vector<struct immovable> from_count(3);
        const std::vector<int> values{1, 2};
        const circular_vector<struct immovable> from_iterators(
            values.begin(),
            values.end()
        );
        const circular_vector<struct unassignable> from_list{{1}, {2}};
        const circular_vector<struct unassignable> copy = from_list;

        EXPECT_EQ(from_count.back().value, 5);
        EXPECT_EQ(from_iterators.back().value, 2);
        EXPECT_EQ(copy.back().value, 2);
    }

    TEST_F(constructor_tests, copy_constructor__unwraps) {
        const int_vector src_vec = starting_at<int>(3, 4, {1, 2, 3});

        const int_vector dst_vec = src_vec;

        EXPECT_THAT(dst_vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(dst_vec.capacity(), 3u);
        EXPECT_EQ(&dst_vec.back(), &dst_vec.front() + 2);
    }

    TEST_F(constructor_tests, move_constructor__keeps_iterators) {
        int_vector src_vec = starting_at<int>(3, 4, {1, 2, 3});
        const int_vector::iterator it = src_vec.begin() + 1;

        const int_vector dst_vec = std::move(src_vec);

        EXPECT_THAT(dst_vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(&*it, &dst_vec[1]);
        EXPECT_EQ(dst_vec.begin() + 1, it);

        // The moved-from vector can be used again.
        src_vec.push_front(4);
        EXPECT_THAT(src_vec, ElementsAre(4));
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto value = std::make_shared<int>(42);

        {
            const circular_vector<std::shared_ptr<int>> vec(3, value);

            EXPECT_EQ(value.use_count(), 4);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    TEST_F(destructor_tests, frees_buffer) {
        struct allocation_stats stats;

        {
            circular_vector<int, fixed> vec(fixed(&stats, 1));
            for (int i = 0; i < 100; ++i) {
                vec.push_back(i);
            }
        }

        EXPECT_GT(stats.allocations, 1);
        EXPECT_EQ(stats.allocations, stats.deallocations);
        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(destructor_tests, is_not_trivial) {
        static_assert(!std::is_trivially_destructible_v<int_vector>);
        static_assert(std::is_nothrow_destructible_v<int_vector>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__into_smaller) {
        const string_vector src_vec{"a", "b", "c"};
        string_vector dst_vec{"x"};

        dst_vec = src_vec;

        EXPECT_EQ(dst_vec, src_vec);
    }

    TEST_F(operator_tests, copy_assignment__into_larger) {
        const string_vector src_vec{"a"};
        string_vector dst_vec{"x", "y", "z"};
        const std::string* const data = &dst_vec.front();

        dst_vec = src_vec;

        EXPECT_THAT(dst_vec, ElementsAre("a"));
        EXPECT_EQ(&dst_vec.front(), data);
    }

    TEST_F(operator_tests, copy_assignment__self) {
        string_vector vec{"a", "b"};
        const string_vector& vec_ref = vec;

        vec = vec_ref;

        EXPECT_THAT(vec, ElementsAre("a", "b"));
    }

    TEST_F(operator_tests, move_assignment__steals_buffer) {
        int_vector src_vec{1, 2};
        int_vector dst_vec{9, 9, 9};
        const int* const data = &src_vec.front();

        dst_vec = std::move(src_vec);

        EXPECT_EQ(&dst_vec.front(), data);
        EXPECT_THAT(dst_vec, ElementsAre(1, 2));
        EXPECT_TRUE(src_vec.empty());
    }

    TEST_F(operator_tests, move_assignment__self) {
        int_vector vec{1, 2};
        int_vector& vec_ref = vec;

        vec = std::move(vec_ref);

        EXPECT_THAT(vec, ElementsAre(1, 2));
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<int_vector>);
        static_assert(
            std::is_nothrow_move_assignable_v<
                circular_vector<int, propagating>
            >
        );
        static_assert(
            !std::is_nothrow_move_assignable_v<circular_vector<int, fixed>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_vector vec{9};

        vec = {1, 2, 3};

        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
    }

    TEST_F(operator_tests, subscript__returns_element) {
        int_vector vec{1, 2, 3};

        vec[1] = 5;

        EXPECT_EQ(vec[1], 5);
        EXPECT_EQ(&vec[2], &vec.front() + 2);
        EXPECT_EQ(std::as_const(vec)[0], 1);
    }

    TEST_F(operator_tests, equality) {
        EXPECT_EQ((int_vector{1, 2}), (int_vector{1, 2}));
        EXPECT_NE((int_vector{1, 2}), (int_vector{1, 2, 3}));
        EXPECT_NE((int_vector{1, 2}), (int_vector{1, 3}));
        EXPECT_EQ(int_vector(), int_vector());
        static_assert(
            !std::equality_comparable<circular_vector<struct unordered>>
        );
    }

    TEST_F(operator_tests, three_way__strong_ordering) {
        static_assert(
            std::is_same_v<
                decltype(int_vector() <=> int_vector()),
                std::strong_ordering
            >
        );

        EXPECT_TRUE((int_vector{1, 2} <=> int_vector{1, 3}) < 0);
        EXPECT_TRUE((int_vector{1, 2} <=> int_vector{1, 2, 0}) < 0);
        EXPECT_TRUE((int_vector{2} <=> int_vector{1, 9}) > 0);
        EXPECT_TRUE((int_vector{1} < int_vector{1, 0}));
    }

    TEST_F(operator_tests, three_way__weak_ordering) {
        const circular_vector<struct less_only> lhs{{1}, {2}};
        const circular_vector<struct less_only> rhs{{1}, {3}};

        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        EXPECT_EQ(lhs <=> rhs, std::weak_ordering::less);
        EXPECT_EQ(lhs <=> lhs, std::weak_ordering::equivalent);
        static_assert(
            !std::three_way_comparable<circular_vector<struct unordered>>
        );
    }

    TEST_F(operator_tests, three_way__partial_ordering) {
        const double nan = std::numeric_limits<double>::quiet_NaN();

        EXPECT_EQ(
            (circular_vector<double>{nan} <=> circular_vector<double>{1.0}),
            std::partial_ordering::unordered
        );
    }

    TEST_F(operator_tests, subscript__wraps_around) {
        int_vector vec = starting_at<int>(3, 4, {1, 2, 3});

        EXPECT_EQ(vec[0], 1);
        EXPECT_EQ(vec[2], 3);
        EXPECT_EQ(vec[3], 1);
        EXPECT_EQ(std::as_const(vec)[7], 2);
        EXPECT_EQ(&vec[1], &vec[0] - 3);
    }

    TEST_F(operator_tests, comparisons__ignore_start) {
        const int_vector lhs = starting_at<int>(3, 4, {1, 2, 3});
        const int_vector rhs{1, 2, 3};

        EXPECT_EQ(lhs, rhs);
        EXPECT_EQ(lhs <=> rhs, std::strong_ordering::equal);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, assign_count__grows_and_shrinks) {
        int_vector vec{1, 2};

        vec.assign(5, 7);

        EXPECT_THAT(vec, ElementsAre(7, 7, 7, 7, 7));

        vec.assign(2, 3);

        EXPECT_THAT(vec, ElementsAre(3, 3));
        EXPECT_GE(vec.capacity(), 5u);
    }

    TEST_F(method_tests, assign_count__own_element) {
        string_vector vec{"a", "b", "c"};

        vec.assign(6, vec[1]);

        EXPECT_THAT(vec, ElementsAre("b", "b", "b", "b", "b", "b"));

        vec.assign(2, vec[5]);

        EXPECT_THAT(vec, ElementsAre("b", "b"));
    }

    TEST_F(method_tests, assign_iterators__forward_and_input) {
        int_vector vec{9, 9, 9, 9};
        const std::list<int> values{1, 2};

        vec.assign(values.begin(), values.end());

        EXPECT_THAT(vec, ElementsAre(1, 2));

        auto input = input_of("4 5 6 7 8");
        vec.assign(
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(vec, ElementsAre(4, 5, 6, 7, 8));

        auto shorter = input_of("1");
        vec.assign(
            std::istream_iterator<int>(shorter),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(vec, ElementsAre(1));
    }

    TEST_F(method_tests, assign_initializer_list_and_range) {
        int_vector vec;

        vec.assign({3, 2, 1});

        EXPECT_THAT(vec, ElementsAre(3, 2, 1));

        vec.assign_range(std::views::iota(5, 8));

        EXPECT_THAT(vec, ElementsAre(5, 6, 7));
    }

    TEST_F(method_tests, at__checks_bounds) {
        int_vector vec{1, 2};

        EXPECT_EQ(vec.at(1), 2);

        vec.at(0) = 5;

        EXPECT_EQ(vec[0], 5);
        EXPECT_THROW(static_cast<void>(vec.at(2)), std::out_of_range);
        EXPECT_THROW(
            static_cast<void>(std::as_const(vec).at(99)),
            std::out_of_range
        );
        EXPECT_THROW(static_cast<void>(int_vector().at(0)), std::out_of_range);
    }

    TEST_F(method_tests, front_and_back) {
        int_vector vec{1, 2, 3};

        EXPECT_EQ(vec.front(), 1);
        EXPECT_EQ(vec.back(), 3);
        EXPECT_EQ(&vec.back(), &vec.front() + 2);

        vec.back() = 9;

        EXPECT_EQ(vec[2], 9);
    }

    TEST_F(method_tests, iterators__walk_elements) {
        int_vector vec{1, 2, 3};

        EXPECT_EQ(&*vec.begin(), &vec.front());
        EXPECT_EQ(vec.end() - vec.begin(), 3);
        EXPECT_EQ(vec.cend(), vec.begin() + 3);
        EXPECT_THAT(
            int_vector(vec.rbegin(), vec.rend()),
            ElementsAre(3, 2, 1)
        );
        EXPECT_THAT(
            int_vector(vec.crbegin(), vec.crend()),
            ElementsAre(3, 2, 1)
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_vector&>().begin()),
                int_vector::const_iterator
            >
        );
    }

    TEST_F(method_tests, max_size__fits_pointer_differences) {
        EXPECT_LE(
            int_vector().max_size(),
            static_cast<std::size_t>(
                std::numeric_limits<std::ptrdiff_t>::max()
            ) / sizeof(int)
        );
        EXPECT_GT(int_vector().max_size(), 1u << 20);
    }

    TEST_F(method_tests, reserve__grows_capacity_only) {
        int_vector vec{1, 2};

        vec.reserve(10);

        EXPECT_EQ(vec.capacity(), 10u);
        EXPECT_THAT(vec, ElementsAre(1, 2));

        const int* const data = &vec.front();
        vec.reserve(4);

        EXPECT_EQ(vec.capacity(), 10u);
        EXPECT_EQ(&vec.front(), data);
    }

    TEST_F(method_tests, reserve__too_large_throws) {
        int_vector vec;

        EXPECT_THROW(vec.reserve(vec.max_size() + 1), std::length_error);
        EXPECT_EQ(vec.capacity(), 0u);
    }

    TEST_F(method_tests, shrink_to_fit__fits_size) {
        int_vector vec{1, 2, 3};
        vec.reserve(50);

        vec.shrink_to_fit();

        EXPECT_EQ(vec.capacity(), 3u);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));

        vec.clear();
        vec.shrink_to_fit();

        EXPECT_EQ(vec.capacity(), 0u);
    }

    TEST_F(method_tests, clear__keeps_capacity) {
        int_vector vec{1, 2, 3};

        vec.clear();

        EXPECT_TRUE(vec.empty());
        EXPECT_EQ(vec.capacity(), 3u);
    }

    TEST_F(method_tests, insert__positions) {
        int_vector vec{2, 4};
        vec.reserve(10);

        const auto first = vec.insert(vec.begin(), 1);
        const auto middle = vec.insert(vec.begin() + 2, 3);
        const auto last = vec.insert(vec.end(), 5);

        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5));
        EXPECT_EQ(first, vec.begin());
        EXPECT_EQ(middle, vec.begin() + 2);
        EXPECT_EQ(last, vec.begin() + 4);
    }

    TEST_F(method_tests, insert__reallocating) {
        int_vector vec{1, 3};
        vec.shrink_to_fit();

        const auto it = vec.insert(vec.begin() + 1, 2);

        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(*it, 2);
    }

    TEST_F(method_tests, insert__moves_rvalue) {
        move_only_vector vec;
        vec.push_back(std::make_unique<int>(2));
        auto value = std::make_unique<int>(1);

        vec.insert(vec.begin(), std::move(value));

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(*vec[0], 1);
        EXPECT_EQ(*vec[1], 2);
    }

    TEST_F(method_tests, insert__own_element) {
        string_vector vec{"a", "b", "c"};
        vec.reserve(10);

        vec.insert(vec.begin(), vec.back());

        EXPECT_THAT(vec, ElementsAre("c", "a", "b", "c"));

        vec.shrink_to_fit();
        vec.insert(vec.begin() + 1, vec[3]);

        EXPECT_THAT(vec, ElementsAre("c", "c", "a", "b", "c"));
    }

    TEST_F(method_tests, insert_count__both_paths) {
        int_vector vec{1, 5};
        vec.reserve(10);

        vec.insert(vec.begin() + 1, 2, 3);

        EXPECT_THAT(vec, ElementsAre(1, 3, 3, 5));

        vec.shrink_to_fit();
        const auto it = vec.insert(vec.end(), 3, 7);

        EXPECT_THAT(vec, ElementsAre(1, 3, 3, 5, 7, 7, 7));
        EXPECT_EQ(it, vec.begin() + 4);
        const auto unchanged = vec.insert(vec.begin(), 0, 9);

        EXPECT_EQ(unchanged, vec.begin());
    }

    TEST_F(method_tests, insert_count__own_element) {
        string_vector vec{"a", "b"};
        vec.reserve(10);

        vec.insert(vec.begin(), 2, vec[1]);

        EXPECT_THAT(vec, ElementsAre("b", "b", "a", "b"));

        vec.shrink_to_fit();
        vec.insert(vec.begin(), 2, vec[2]);

        EXPECT_THAT(vec, ElementsAre("a", "a", "b", "b", "a", "b"));
    }

    TEST_F(method_tests, insert_iterators__forward) {
        int_vector vec{1, 5};
        const std::forward_list<int> values{2, 3, 4};

        vec.insert(vec.begin() + 1, values.begin(), values.end());

        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5));

        vec.reserve(20);
        const auto it = vec.insert(vec.begin(), values.begin(), values.end());

        EXPECT_THAT(vec, ElementsAre(2, 3, 4, 1, 2, 3, 4, 5));
        EXPECT_EQ(it, vec.begin());
    }

    TEST_F(method_tests, insert_iterators__input) {
        int_vector vec{1, 5};
        auto input = input_of("2 3 4");

        const auto it = vec.insert(
            vec.begin() + 1,
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5));
        EXPECT_EQ(it, vec.begin() + 1);
    }

    TEST_F(method_tests, insert_initializer_list_and_range) {
        int_vector vec{1, 6};

        vec.insert(vec.begin() + 1, {2, 3});
        vec.insert_range(vec.begin() + 3, std::views::iota(4, 6));

        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5, 6));
    }

    TEST_F(method_tests, emplace__constructs_in_place) {
        circular_vector<std::pair<int, std::string>> vec;

        vec.emplace(vec.end(), 2, "b");
        vec.emplace(vec.begin(), 1, "a");

        EXPECT_EQ(vec[0], (std::pair<int, std::string>(1, "a")));
        EXPECT_EQ(vec[1], (std::pair<int, std::string>(2, "b")));
    }

    TEST_F(method_tests, emplace_back__returns_new_element) {
        string_vector vec;

        std::string& added = vec.emplace_back(3, 'z');

        EXPECT_EQ(added, "zzz");
        EXPECT_EQ(&added, &vec.back());
    }

    TEST_F(method_tests, push_back__own_element_while_growing) {
        string_vector vec{"a"};
        vec.shrink_to_fit();

        for (int i = 0; i < 6; ++i) {
            vec.push_back(vec.front());
        }

        EXPECT_THAT(vec, ::testing::Each("a"));
        EXPECT_EQ(vec.size(), 7u);
    }

    TEST_F(method_tests, push_back__grows_geometrically) {
        int_vector vec;
        std::vector<std::size_t> capacities;

        for (int i = 0; i < 9; ++i) {
            vec.push_back(i);
            capacities.push_back(vec.capacity());
        }

        EXPECT_THAT(capacities, ElementsAre(1, 2, 4, 4, 8, 8, 8, 8, 16));
    }

    TEST_F(method_tests, push_back__copies_and_moves) {
        move_only_vector moved;
        auto value = std::make_unique<int>(1);

        moved.push_back(std::move(value));

        EXPECT_EQ(value, nullptr);

        string_vector copied;
        const std::string text = "t";
        copied.push_back(text);

        EXPECT_EQ(text, "t");
        EXPECT_THAT(copied, ElementsAre("t"));
    }

    TEST_F(method_tests, append_range) {
        int_vector vec{1};

        vec.append_range(std::list<int>{2, 3});
        vec.append_range(std::views::iota(4, 6));

        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5));
    }

    TEST_F(method_tests, pop_back__removes_last) {
        const auto value = std::make_shared<int>(1);
        circular_vector<std::shared_ptr<int>> vec{value, value};

        vec.pop_back();

        EXPECT_EQ(vec.size(), 1u);
        EXPECT_EQ(value.use_count(), 2);
    }

    TEST_F(method_tests, erase__one) {
        int_vector vec{1, 2, 3, 4};

        const auto it = vec.erase(vec.begin() + 1);

        EXPECT_THAT(vec, ElementsAre(1, 3, 4));
        EXPECT_EQ(*it, 3);

        const auto last = vec.erase(vec.end() - 1);

        EXPECT_EQ(last, vec.end());
    }

    TEST_F(method_tests, erase__range) {
        int_vector vec{1, 2, 3, 4, 5};

        const auto it = vec.erase(vec.begin() + 1, vec.begin() + 3);

        EXPECT_THAT(vec, ElementsAre(1, 4, 5));
        EXPECT_EQ(*it, 4);

        const auto none = vec.erase(vec.begin(), vec.begin());

        EXPECT_EQ(none, vec.begin());

        const auto all = vec.erase(vec.begin(), vec.end());

        EXPECT_EQ(all, vec.end());
        EXPECT_TRUE(vec.empty());
    }

    TEST_F(method_tests, erase__destroys_removed) {
        const auto value = std::make_shared<int>(1);
        circular_vector<std::shared_ptr<int>> vec{value, value, value};

        vec.erase(vec.begin(), vec.begin() + 2);

        EXPECT_EQ(value.use_count(), 2);
    }

    TEST_F(method_tests, resize__grows_and_shrinks) {
        int_vector vec{1, 2};

        vec.resize(4);

        EXPECT_THAT(vec, ElementsAre(1, 2, 0, 0));

        vec.resize(6, 9);

        EXPECT_THAT(vec, ElementsAre(1, 2, 0, 0, 9, 9));

        vec.resize(1);

        EXPECT_THAT(vec, ElementsAre(1));
    }

    TEST_F(method_tests, resize__own_element_while_growing) {
        string_vector vec{"a", "b"};
        vec.shrink_to_fit();

        vec.resize(5, vec[1]);

        EXPECT_THAT(vec, ElementsAre("a", "b", "b", "b", "b"));
    }

    TEST_F(method_tests, swap__exchanges_buffers) {
        int_vector lhs{1, 2};
        int_vector rhs{3};
        const int* const lhs_data = &lhs.front();

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(3));
        EXPECT_THAT(rhs, ElementsAre(1, 2));
        EXPECT_EQ(&rhs.front(), lhs_data);
        static_assert(std::is_nothrow_swappable_v<int_vector>);
    }

    TEST_F(method_tests, push_front__wraps_to_end_of_buffer) {
        int_vector vec;
        vec.reserve(4);
        vec.push_back(3);
        const int* const third = &vec.front();

        vec.push_front(2);
        EXPECT_EQ(&vec.front(), third + 3);
        EXPECT_EQ(vec.emplace_front(1), 1);

        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(&vec.back(), third);
        EXPECT_EQ(vec.capacity(), 4u);
    }

    TEST_F(method_tests, push_front__grows_geometrically) {
        int_vector vec;
        std::size_t growths = 0;
        for (int i = 0; i < 1000; ++i) {
            const std::size_t cap = vec.capacity();
            vec.push_front(i);
            growths += vec.capacity() != cap;
        }

        EXPECT_EQ(vec.front(), 999);
        EXPECT_EQ(vec.back(), 0);
        EXPECT_LE(growths, 11u);
    }

    TEST_F(method_tests, push_front__own_element) {
        string_vector vec{"a", "b"};

        vec.push_front(vec.back());
        vec.push_front(vec.back());

        EXPECT_THAT(vec, ElementsAre("b", "b", "a", "b"));
    }

    TEST_F(method_tests, push_front__move_only) {
        move_only_vector vec;
        vec.push_front(std::make_unique<int>(2));
        vec.push_front(std::make_unique<int>(1));

        EXPECT_EQ(*vec[0], 1);
        EXPECT_EQ(*vec[1], 2);
    }

    TEST_F(method_tests, pop_front__keeps_references) {
        string_vector vec{"a", "b", "c"};
        const std::string& last = vec.back();

        vec.pop_front();
        vec.push_front("d");
        vec.pop_front();
        vec.pop_front();

        EXPECT_THAT(vec, ElementsAre("c"));
        EXPECT_EQ(&last, &vec.front());

        vec.pop_front();
        EXPECT_TRUE(vec.empty());
    }

    TEST_F(method_tests, queue__never_grows) {
        int_vector vec;
        vec.reserve(3);
        for (int i = 0; i < 100; ++i) {
            vec.push_back(i);
            vec.push_back(i);
            vec.pop_front();
            vec.pop_front();
        }

        EXPECT_TRUE(vec.empty());
        EXPECT_EQ(vec.capacity(), 3u);
    }

    TEST_F(method_tests, prepend_range__keeps_order) {
        for_each_layout<std::string>([](const auto& make, std::size_t) {
            for (std::size_t count = 0; count <= 4; ++count) {
                const std::list<std::string> added(count, "9");
                string_vector vec = make();
                std::deque<std::string> expected(vec.begin(), vec.end());
                expected.insert(
                    expected.begin(),
                    added.begin(),
                    added.end()
                );

                vec.prepend_range(added);

                EXPECT_THAT(vec, ElementsAreArray(expected));
            }

            auto input = input_of("7 8");
            string_vector vec = make();
            std::deque<std::string> expected(vec.begin(), vec.end());
            expected.insert(expected.begin(), {"7", "8"});

            vec.prepend_range(std::views::istream<std::string>(input));

            EXPECT_THAT(vec, ElementsAreArray(expected));
        });
    }

    TEST_F(method_tests, push_back_overwrite__keeps_latest) {
        int_vector vec;
        vec.reserve(3);
        for (int i = 1; i <= 5; ++i) {
            EXPECT_EQ(vec.push_back_overwrite(i), i);
        }
        EXPECT_THAT(vec, ElementsAre(3, 4, 5));

        const int value = 6;
        vec.push_back_overwrite(value);

        EXPECT_THAT(vec, ElementsAre(4, 5, 6));
        EXPECT_EQ(vec.capacity(), 3u);
    }

    TEST_F(method_tests, push_front_overwrite__keeps_latest) {
        int_vector vec;
        vec.reserve(3);
        for (int i = 1; i <= 5; ++i) {
            EXPECT_EQ(vec.push_front_overwrite(i), i);
        }
        EXPECT_THAT(vec, ElementsAre(5, 4, 3));

        const int value = 6;
        vec.push_front_overwrite(value);

        EXPECT_THAT(vec, ElementsAre(6, 5, 4));
        EXPECT_EQ(vec.capacity(), 3u);
    }

    TEST_F(method_tests, reserve_and_shrink__every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            const string_vector original = make();

            string_vector vec = make();
            vec.reserve(10);
            EXPECT_EQ(vec, original);
            EXPECT_EQ(vec.capacity(), 10u);

            vec.shrink_to_fit();
            EXPECT_EQ(vec, original);
            EXPECT_EQ(vec.capacity(), n);
        });
    }

    TEST_F(method_tests, insert_and_erase__every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            const string_vector original = make();
            const std::deque<std::string> values(
                original.begin(),
                original.end()
            );
            for (std::size_t i = 0; i <= n; ++i) {
                const auto pos = static_cast<std::ptrdiff_t>(i);

                string_vector vec = make();
                std::deque<std::string> expected = values;
                auto it = vec.insert(vec.begin() + pos, "x");
                expected.insert(expected.begin() + pos, "x");
                EXPECT_THAT(vec, ElementsAreArray(expected));
                EXPECT_EQ(it - vec.begin(), pos);

                vec = make();
                expected = values;
                it = vec.insert(vec.begin() + pos, 2, "y");
                expected.insert(expected.begin() + pos, 2, "y");
                EXPECT_THAT(vec, ElementsAreArray(expected));
                EXPECT_EQ(it - vec.begin(), pos);

                auto input = input_of("7 8 9");
                vec = make();
                expected = values;
                it = vec.insert_range(
                    vec.begin() + pos,
                    std::views::istream<std::string>(input)
                );
                expected.insert(expected.begin() + pos, {"7", "8", "9"});
                EXPECT_THAT(vec, ElementsAreArray(expected));
                EXPECT_EQ(it - vec.begin(), pos);

                for (std::size_t j = i; j <= n; ++j) {
                    const auto end = static_cast<std::ptrdiff_t>(j);
                    vec = make();
                    expected = values;
                    it = vec.erase(vec.begin() + pos, vec.begin() + end);
                    expected.erase(
                        expected.begin() + pos,
                        expected.begin() + end
                    );
                    EXPECT_THAT(vec, ElementsAreArray(expected));
                    EXPECT_EQ(it - vec.begin(), pos);
                }
            }
        });
    }

    TEST_F(method_tests, insert__own_element_every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            for (std::size_t from = 0; from < n; ++from) {
                for (std::size_t to = 0; to <= n; ++to) {
                    const auto pos = static_cast<std::ptrdiff_t>(to);
                    string_vector vec = make();
                    const std::string value = vec[from];
                    std::deque<std::string> expected(vec.begin(), vec.end());

                    vec.insert(vec.begin() + pos, vec[from]);
                    expected.insert(expected.begin() + pos, value);
                    EXPECT_THAT(vec, ElementsAreArray(expected));

                    vec = make();
                    expected.assign(vec.begin(), vec.end());
                    vec.insert(vec.begin() + pos, 3, vec[from]);
                    expected.insert(expected.begin() + pos, 3, value);
                    EXPECT_THAT(vec, ElementsAreArray(expected));
                }
            }
        });
    }

    TEST_F(method_tests, insert__keeps_iterators_before_position) {
        int_vector vec = starting_at<int>(3, 5, {1, 2, 3});
        const int_vector::iterator it = vec.begin() + 1;

        vec.insert(vec.begin() + 2, 9);
        EXPECT_EQ(*it, 2);

        vec.erase(vec.begin() + 2, vec.end());
        EXPECT_EQ(*it, 2);
        EXPECT_EQ(it + 1, vec.end());
    }

    TEST_F(method_tests, assign__every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            for (std::size_t count = 0; count <= 7; ++count) {
                const std::vector<std::string> values(count, "9");

                string_vector vec = make();
                vec.assign(count, "9");
                EXPECT_THAT(vec, ElementsAreArray(values));

                vec = make();
                vec.assign_range(values);
                EXPECT_THAT(vec, ElementsAreArray(values));

                if (n != 0) {
                    vec = make();
                    const std::string last = vec.back();
                    vec.assign(count, vec.back());
                    EXPECT_EQ(vec, string_vector(count, last));
                }
            }

            auto input = input_of("7 8 9");
            string_vector vec = make();
            vec.assign_range(std::views::istream<std::string>(input));
            EXPECT_THAT(vec, ElementsAre("7", "8", "9"));
        });
    }

    TEST_F(method_tests, sized_input_range) {
        // Single-pass, but its size is known, so nothing has to grow twice.
        auto input = input_of("1 2 3 4 5 6 7 8 9");
        auto next = [&](const std::ptrdiff_t n) {
            return std::ranges::subrange(
                std::counted_iterator(std::istream_iterator<int>(input), n),
                std::default_sentinel
            );
        };

        int_vector vec(std::from_range, next(2));
        EXPECT_EQ(vec.capacity(), 2u);
        vec.append_range(next(3));
        EXPECT_EQ(vec.capacity(), 5u);
        EXPECT_EQ(vec.size(), 5u);
    }

    TEST_F(method_tests, append_range__needs_no_assignment) {
        circular_vector<struct unassignable> vec{{1}};
        const std::vector<struct unassignable> values{{2}, {3}};

        vec.append_range(values);
        vec.prepend_range(values);
        vec.resize(6, {4});

        EXPECT_EQ(vec.front().value, 2);
        EXPECT_EQ(vec.back().value, 4);
    }

    TEST_F(method_tests, rotate__every_layout_and_distance) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            for (std::size_t k = 0; k <= 2 * n; ++k) {
                string_vector vec = make();
                std::vector<std::string> expected(vec.begin(), vec.end());
                if (n != 0) {
                    std::rotate(
                        expected.begin(),
                        expected.begin() + static_cast<std::ptrdiff_t>(k % n),
                        expected.end()
                    );
                }

                vec.rotate_left(k);
                EXPECT_THAT(vec, ElementsAreArray(expected));

                vec.rotate_right(k);
                EXPECT_EQ(vec, make());
            }
        });
    }

    TEST_F(method_tests, make_contiguous__every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            string_vector vec = make();
            const std::size_t cap = vec.capacity();

            const std::span<std::string> span = vec.make_contiguous();

            EXPECT_EQ(vec, make());
            EXPECT_EQ(span.size(), n);
            EXPECT_TRUE(std::ranges::equal(span, vec));
            EXPECT_EQ(vec.capacity(), cap);
            if (n != 0) {
                EXPECT_EQ(span.data(), &vec.front());
                EXPECT_EQ(&span.back(), &vec.back());
            }
        });

        EXPECT_TRUE(int_vector().make_contiguous().empty());
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        int_vector lhs = starting_at<int>(3, 4, {1, 2, 3});
        int_vector rhs{4};
        const int_vector::iterator it = lhs.begin() + 2;

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(4));
        EXPECT_THAT(rhs, ElementsAre(1, 2, 3));
        EXPECT_EQ(*it, 3);
        EXPECT_EQ(it + 1, rhs.end());
    }

    // Compares a long run of random changes with the same ones made to a
    // `std::deque`.
    TEST_F(method_tests, random_operations__match_deque) {
        std::mt19937 random(42);
        string_vector vec;
        std::deque<std::string> expected;

        for (int step = 0; step < 20'000; ++step) {
            const std::string value(1 + random() % 40, 'a' + random() % 26);
            const auto pos = static_cast<std::ptrdiff_t>(
                random() % (expected.size() + 1)
            );

            switch (random() % 9) {
            case 0:
                vec.push_back(value);
                expected.push_back(value);
                break;
            case 1:
                vec.push_front(value);
                expected.push_front(value);
                break;
            case 2:
                if (!expected.empty()) {
                    vec.pop_back();
                    expected.pop_back();
                }
                break;
            case 3:
                if (!expected.empty()) {
                    vec.pop_front();
                    expected.pop_front();
                }
                break;
            case 4:
                vec.insert(vec.begin() + pos, value);
                expected.insert(expected.begin() + pos, value);
                break;
            case 5:
                vec.insert(vec.begin() + pos, 3, value);
                expected.insert(expected.begin() + pos, 3, value);
                break;
            case 6:
                if (static_cast<std::size_t>(pos) < expected.size()) {
                    vec.erase(vec.begin() + pos);
                    expected.erase(expected.begin() + pos);
                }
                break;
            case 7:
                if (random() % 8 == 0) {
                    vec.erase(vec.begin() + pos, vec.end());
                    expected.erase(expected.begin() + pos, expected.end());
                    vec.shrink_to_fit();
                }
                break;
            default:
                if (vec.capacity() != 0) {
                    if (vec.size() == vec.capacity()) {
                        expected.pop_front();
                    }
                    vec.push_back_overwrite(value);
                    expected.push_back(value);
                }
                break;
            }

            ASSERT_TRUE(std::ranges::equal(vec, expected)) << step;
        }
    }

    // ── Allocator Tests ─────────────────────────────────────────────────────
    TEST_F(allocator_tests, copy_assignment__propagates) {
        struct allocation_stats stats;

        {
            const circular_vector<int, propagating> src_vec(
                {1, 2},
                propagating(&stats, 1)
            );
            circular_vector<int, propagating> dst_vec(
                {7, 8, 9},
                propagating(&stats, 2)
            );

            dst_vec = src_vec;

            EXPECT_EQ(dst_vec.get_allocator().id, 1);
            EXPECT_THAT(dst_vec, ElementsAre(1, 2));
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, copy_assignment__keeps_allocator) {
        struct allocation_stats stats;

        {
            const circular_vector<int, fixed> src_vec(
                {1, 2},
                fixed(&stats, 1)
            );
            circular_vector<int, fixed> dst_vec(fixed(&stats, 2));

            dst_vec = src_vec;

            EXPECT_EQ(dst_vec.get_allocator().id, 2);
            EXPECT_THAT(dst_vec, ElementsAre(1, 2));
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__propagates) {
        struct allocation_stats stats;

        {
            circular_vector<int, propagating> src_vec(
                {1, 2},
                propagating(&stats, 1)
            );
            circular_vector<int, propagating> dst_vec(
                {9},
                propagating(&stats, 2)
            );
            const int* const data = &src_vec.front();

            dst_vec = std::move(src_vec);

            EXPECT_EQ(dst_vec.get_allocator().id, 1);
            EXPECT_EQ(&dst_vec.front(), data);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__equal_allocator_steals) {
        struct allocation_stats stats;

        {
            circular_vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));
            circular_vector<int, fixed> dst_vec({9}, fixed(&stats, 1));
            const int* const data = &src_vec.front();

            dst_vec = std::move(src_vec);

            EXPECT_EQ(&dst_vec.front(), data);
            EXPECT_TRUE(src_vec.empty());
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__unequal_allocator_moves) {
        struct allocation_stats stats;

        {
            circular_vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));
            circular_vector<int, fixed> dst_vec({9}, fixed(&stats, 2));

            dst_vec = std::move(src_vec);

            EXPECT_EQ(dst_vec.get_allocator().id, 2);
            EXPECT_THAT(dst_vec, ElementsAre(1, 2));
            EXPECT_NE(&dst_vec.front(), &src_vec.front());
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        circular_vector<int, propagating> lhs({1}, propagating(&stats, 1));
        circular_vector<int, propagating> rhs({2}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        EXPECT_THAT(lhs, ElementsAre(2));
    }

    TEST_F(allocator_tests, swap__keeps_equal_allocators) {
        struct allocation_stats stats;
        circular_vector<int, fixed> lhs({1}, fixed(&stats, 1));
        circular_vector<int, fixed> rhs({2, 3}, fixed(&stats, 1));

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(2, 3));
        static_assert(
            !std::is_nothrow_swappable_v<circular_vector<int, fixed>>
        );
        static_assert(
            std::is_nothrow_swappable_v<circular_vector<int, propagating>>
        );
    }

    TEST_F(allocator_tests, polymorphic__reaches_elements) {
        // The allocator constructs each element, so a pmr string is given
        // the vector's memory resource.
        std::pmr::monotonic_buffer_resource resource;
        containers::pmr::circular_vector<std::pmr::string> vec(&resource);

        vec.emplace_front("a string too long for the small buffer");
        vec.push_front("b");
        vec.resize(3);
        vec.insert(vec.begin() + 1, "c");
        vec.rotate_left();

        EXPECT_EQ(vec.size(), 4u);
        for (const std::pmr::string& element : vec) {
            EXPECT_EQ(element.get_allocator().resource(), &resource);
        }
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            circular_vector<int, fixed> vec(fixed(&stats, 1));
            for (int i = 0; i < 50; ++i) {
                vec.insert(vec.begin() + vec.size() / 2, i);
            }
            vec.resize(200);
            vec.shrink_to_fit();
            vec.assign(500, 1);
            vec.erase(vec.begin() + 10, vec.end());
            vec.shrink_to_fit();
            vec.insert(vec.begin(), 100, 2);
            vec.push_front(3);
            vec.prepend_range(std::views::iota(0, 300));
            vec.rotate_left(7);
            vec.make_contiguous();
            circular_vector<int, fixed> copy(vec, fixed(&stats, 3));
            copy = vec;
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    // Each check that throws must leave the vector exactly as it was: same
    // size, capacity, buffer and elements, with nothing leaked.
    TEST_F(exception_tests, push_back__copying_old_elements_throws) {
        throwing::countdown = -1;
        circular_vector<struct throwing> vec{1, 2, 3};
        vec.shrink_to_fit();
        const struct throwing* const data = &vec.front();
        const int live = throwing::live;

        // The first copy is the new element; the third copies an old one.
        throwing::countdown = 3;

        EXPECT_THROW(vec.push_back(4), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_EQ(&vec.front(), data);
        EXPECT_EQ(vec.capacity(), 3u);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, push_back__copying_new_element_throws) {
        throwing::countdown = -1;
        circular_vector<struct throwing> vec{1, 2};
        vec.shrink_to_fit();
        const struct throwing value(9);
        const int live = throwing::live;

        throwing::countdown = 1;

        EXPECT_THROW(vec.push_back(value), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_THAT(vec, ElementsAre(1, 2));
        EXPECT_EQ(vec.capacity(), 2u);
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, reserve__throws) {
        throwing::countdown = -1;
        circular_vector<struct throwing> vec{1, 2, 3, 4};
        const struct throwing* const data = &vec.front();
        const int live = throwing::live;

        throwing::countdown = 3;

        EXPECT_THROW(vec.reserve(100), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_EQ(&vec.front(), data);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, resize__throws) {
        throwing::countdown = -1;
        circular_vector<struct throwing> vec{1, 2};
        vec.reserve(10);
        const int live = throwing::live;

        throwing::countdown = 3;

        EXPECT_THROW(vec.resize(6, throwing(5)), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_THAT(vec, ElementsAre(1, 2));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, insert_middle_reallocating__throws) {
        throwing::countdown = -1;
        circular_vector<struct throwing> vec{1, 2, 3};
        vec.shrink_to_fit();
        const int live = throwing::live;

        for (int fail_at = 1; fail_at <= 4; ++fail_at) {
            throwing::countdown = fail_at;

            EXPECT_THROW(
                vec.insert(vec.begin() + 1, throwing(9)),
                std::runtime_error
            ) << "fail_at = " << fail_at;
            throwing::countdown = -1;
            EXPECT_THAT(vec, ElementsAre(1, 2, 3));
            EXPECT_EQ(vec.capacity(), 3u);
            EXPECT_EQ(throwing::live, live);
        }
    }

    TEST_F(exception_tests, insert_range__throws) {
        throwing::countdown = -1;
        circular_vector<struct throwing> vec{1, 2};
        vec.reserve(10);
        const circular_vector<struct throwing> values{7, 8, 9};
        const int live = throwing::live;

        throwing::countdown = 2;

        EXPECT_THROW(
            vec.insert(vec.begin(), values.begin(), values.end()),
            std::runtime_error
        );
        throwing::countdown = -1;
        EXPECT_THAT(vec, ElementsAre(1, 2));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, growth__moves_when_nothrow) {
        counted_moves::copies = 0;
        circular_vector<struct counted_moves> vec;

        for (int i = 0; i < 100; ++i) {
            vec.emplace_back(i);
        }
        vec.insert(vec.begin(), counted_moves(-1));
        vec.shrink_to_fit();

        EXPECT_EQ(counted_moves::copies, 0);
    }

    TEST_F(exception_tests, length_error) {
        int_vector vec{1};

        EXPECT_THROW(
            vec.insert(vec.end(), vec.max_size(), 0),
            std::length_error
        );
        EXPECT_THROW(vec.resize(vec.max_size() + 1), std::length_error);
        EXPECT_THAT(vec, ElementsAre(1));
    }

    TEST_F(exception_tests, adding__every_layout) {
        // Throws at each copy or move in turn, until none is left to throw.
        using vector = circular_vector<struct throwing>;
        const auto check = [](const auto& add) {
            for_each_layout<struct throwing>(
                [&](const auto& make, std::size_t) {
                    bool threw = true;
                    for (int countdown = 1; threw; ++countdown) {
                        throwing::countdown = -1;
                        vector vec = make();
                        const vector original = vec;
                        const std::size_t cap = vec.capacity();
                        const int live = throwing::live;

                        throwing::countdown = countdown;
                        try {
                            add(vec);
                            threw = false;
                        } catch (const std::runtime_error&) {
                            EXPECT_EQ(vec, original);
                            EXPECT_EQ(vec.capacity(), cap);
                            EXPECT_EQ(throwing::live, live);
                        }
                        throwing::countdown = -1;
                    }
                }
            );
        };
        const std::vector<struct throwing> values{7, 8, 9};

        check([&](vector& vec) { vec.push_back(values[0]); });
        check([&](vector& vec) { vec.push_front(values[0]); });
        check([&](vector& vec) { vec.append_range(values); });
        check([&](vector& vec) { vec.prepend_range(values); });
        check([&](vector& vec) { vec.resize(vec.size() + 3, values[0]); });
        check([&](vector& vec) { vec.insert(vec.end(), 3, values[0]); });
        check([](vector& vec) { vec.reserve(10); });
    }

    TEST_F(exception_tests, changing__leaks_nothing) {
        // These may leave the elements in any valid state.
        using vector = circular_vector<struct throwing>;
        const int live = throwing::live;
        const auto check = [](const auto& change) {
            for_each_layout<struct throwing>(
                [&](const auto& make, std::size_t) {
                    bool threw = true;
                    for (int countdown = 1; threw; ++countdown) {
                        throwing::countdown = -1;
                        vector vec = make();
                        const int others =
                            throwing::live - static_cast<int>(vec.size());

                        throwing::countdown = countdown;
                        try {
                            change(vec);
                            threw = false;
                        } catch (const std::runtime_error&) {
                        }
                        throwing::countdown = -1;
                        EXPECT_EQ(
                            throwing::live - others,
                            static_cast<int>(vec.size())
                        );
                    }
                }
            );
        };

        {
            const std::vector<struct throwing> values{7, 8, 9};

            check([&](vector& vec) { vec.insert(vec.begin(), values[0]); });
            check([&](vector& vec) { vec.insert_range(vec.begin(), values); });
            check([&](vector& vec) { vec.assign_range(values); });
            check([&](vector& vec) { vec.assign(4, values[0]); });
            check([](vector& vec) { vec.make_contiguous(); });
            check([](vector& vec) {
                if (!vec.empty()) {
                    vec.erase(vec.begin());
                }
            });
        }

        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, length_error__count_overflows) {
        // The new size would overflow, not just be too large.
        int_vector vec{1, 2, 3};
        const std::size_t huge = std::numeric_limits<std::size_t>::max() - 1;

        EXPECT_THROW(vec.insert(vec.begin(), huge, 1), std::length_error);
        EXPECT_THROW(vec.resize(huge), std::length_error);
        EXPECT_THROW(vec.assign(huge, 1), std::length_error);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, builds_at_compile_time) {
        constexpr int sum = [] {
            int_vector vec;
            for (int i = 1; i <= 10; ++i) {
                vec.push_back(i);
            }
            vec.insert(vec.begin(), 2, vec.back());
            vec.erase(vec.begin() + 5);
            int total = 0;
            for (const int x : vec) {
                total += x;
            }
            return total;
        }();

        static_assert(sum == 55 + 20 - 4);

        SUCCEED();
    }

    TEST_F(constexpr_tests, sorts_and_compares_at_compile_time) {
        static_assert([] {
            int_vector vec{5, 3, 4, 1, 2};
            std::ranges::sort(vec);
            int_vector copy = vec;
            copy.resize(7, copy[0]);
            copy.shrink_to_fit();
            return vec == int_vector{1, 2, 3, 4, 5} &&
                copy == int_vector{1, 2, 3, 4, 5, 1, 1} &&
                vec < copy;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, nested_vectors_at_compile_time) {
        // Elements that own memory, inserted from an element of the same
        // vector while it reallocates. A constant expression can't read
        // freed memory, so this also checks the aliasing handling.
        static_assert([] {
            circular_vector<int_vector> vec{{1}, {2, 2}};
            vec.shrink_to_fit();
            vec.insert(vec.begin(), vec[1]);
            vec.emplace_back(3, 7);
            vec.erase(vec.begin() + 1);
            return vec == circular_vector<int_vector>{
                {2, 2},
                {2, 2},
                {7, 7, 7}
            };
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, circular_methods_at_compile_time) {
        // Elements that own memory, so a leak or a double free doesn't
        // compile.
        static_assert([] {
            circular_vector<int_vector> vec;
            vec.reserve(4);
            vec.emplace_back(1, 2);
            vec.emplace_front(1, 1);
            vec.push_back(int_vector(1, 3));
            vec.rotate_left();
            vec.make_contiguous();
            vec.push_front_overwrite(int_vector(1, 9));
            vec.push_front_overwrite(int_vector(1, 8));
            vec.pop_back();
            return vec.size() == 3 && vec[0][0] == 8 && vec[1][0] == 9 &&
                vec[2][0] == 2;
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase__removes_matching) {
        int_vector vec{1, 2, 1, 3, 1};

        EXPECT_EQ(containers::erase(vec, 1), 3u);
        EXPECT_THAT(vec, ElementsAre(2, 3));
        EXPECT_EQ(containers::erase(vec, 7), 0u);
    }

    TEST_F(function_tests, erase_if__removes_matching) {
        int_vector vec{1, 2, 3, 4, 5, 6};

        EXPECT_EQ(
            containers::erase_if(vec, [](int x) { return x % 2 == 0; }),
            3u
        );
        EXPECT_THAT(vec, ElementsAre(1, 3, 5));
    }

    TEST_F(function_tests, swap__free_function) {
        int_vector lhs{1};
        int_vector rhs{2, 3};

        using std::swap;
        swap(lhs, rhs);

        EXPECT_THAT(lhs, ElementsAre(2, 3));
        EXPECT_THAT(rhs, ElementsAre(1));
    }

    TEST_F(function_tests, incomplete_element_type) {
        struct tree root;
        root.children.resize(2);
        root.children[1].children.push_back(tree{7, {}});

        EXPECT_EQ(root.children.size(), 2u);
        EXPECT_EQ(root.children[1].children[0].value, 7);
    }
} // namespace containers::circular_vector_testing
