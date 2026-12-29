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
#include <new>
#include <random>
#include <ranges>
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
#include <containers/deque.hpp>

namespace containers::deque_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::deque;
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

            // A copied deque gets an allocator with an id 100 higher, so
            // tests can see this was called.
            [[nodiscard]]
            auto select_on_container_copy_construction() const
                -> struct test_allocator {
                return test_allocator(this->stats, this->id + 100);
            }
        };

        // ── `struct failing_allocator` Definition ───────────────────────────
        // Counts down `countdown`, and the allocation that reaches 0 throws.
        template<typename T>
        struct failing_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            // ── Fields ──────────────────────────────────────────────────────
            struct allocation_stats* stats;

            // Zero or less never throws.
            int* countdown;

            // ── Constructors ────────────────────────────────────────────────
            failing_allocator(
                struct allocation_stats* const stats,
                int* const countdown
            ) noexcept : stats(stats), countdown(countdown) {}

            template<typename U>
            failing_allocator(
                const struct failing_allocator<U>& other
            ) noexcept : stats(other.stats), countdown(other.countdown) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const struct failing_allocator&,
                const struct failing_allocator&
            ) noexcept -> bool = default;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> T* {
                if (*this->countdown > 0 && --*this->countdown == 0) {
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
        };

        // ── `class fancy_pointer` Definition ────────────────────────────────
        // A pointer that isn't a built-in one, with only what the standard
        // asks of an allocator's pointer type.
        template<typename T>
        class fancy_pointer {
        public:
            // ── Type Aliases ────────────────────────────────────────────────
            using iterator_category = std::random_access_iterator_tag;

            using value_type = std::remove_cv_t<T>;

            using difference_type = std::ptrdiff_t;

            using pointer = fancy_pointer;

            using reference = std::add_lvalue_reference_t<T>;

            using element_type = T;

        private:
            // ── Fields ──────────────────────────────────────────────────────
            T* raw = nullptr;

        public:
            // ── Constructors ────────────────────────────────────────────────
            fancy_pointer() = default;

            fancy_pointer(std::nullptr_t) noexcept {}

            explicit fancy_pointer(T* const raw) noexcept : raw(raw) {}

            // ── Static Methods ──────────────────────────────────────────────
            [[nodiscard]]
            static auto pointer_to(T& value) noexcept -> fancy_pointer {
                return fancy_pointer(std::addressof(value));
            }

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator*() const noexcept -> reference { return *this->raw; }

            [[nodiscard]]
            auto operator->() const noexcept -> T* { return this->raw; }

            [[nodiscard]]
            explicit operator bool() const noexcept {
                return this->raw != nullptr;
            }

            [[nodiscard]]
            friend auto operator==(
                const fancy_pointer&,
                const fancy_pointer&
            ) noexcept -> bool = default;
        };

        // ── `struct fancy_allocator` Definition ─────────────────────────────
        template<typename T>
        struct fancy_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            using pointer = fancy_pointer<T>;

            using const_pointer = fancy_pointer<const T>;

            using void_pointer = void*;

            using const_void_pointer = const void*;

            // ── Constructors ────────────────────────────────────────────────
            fancy_allocator() = default;

            template<typename U>
            fancy_allocator(const struct fancy_allocator<U>&) noexcept {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const struct fancy_allocator&,
                const struct fancy_allocator&
            ) noexcept -> bool = default;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> pointer {
                return pointer(std::allocator<T>().allocate(n));
            }

            void deallocate(const pointer ptr, const std::size_t n) noexcept {
                std::allocator<T>().deallocate(ptr.operator->(), n);
            }
        };

        // ── `struct throwing` Definition ────────────────────────────────────
        // Copies, moves and assignments count down `countdown`, and the one
        // that reaches 0 throws. `live` counts objects not yet destroyed.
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
        // Holds a deque of itself while still incomplete. `std::deque` doesn't
        // promise this, but the implementations allow it.
        struct tree {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            deque<struct tree> children;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_deque = deque<int>;

        using string_deque = deque<std::string>;

        using move_only_deque = deque<std::unique_ptr<int>>;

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

        // The number of ints in a block.
        constexpr std::size_t block = detail::deque::block_size<int>;

        // A deque of `values` whose first element is at offset `offset` in
        // its block, with an unused block before it if `spare`.
        template<typename T>
        [[nodiscard]]
        constexpr auto starting_at(
            const std::size_t offset,
            const bool spare,
            const std::vector<T>& values
        ) -> deque<T> {
            const std::size_t skipped =
                offset + (spare ? detail::deque::block_size<T> : 0);
            deque<T> result;
            for (std::size_t i = 0; i < skipped; ++i) {
                result.push_back(element_of<T>(0));
            }
            result.append_range(values);
            for (std::size_t i = 0; i < skipped; ++i) {
                result.pop_front();
            }
            return result;
        }

        // Calls `check(make, n)` for deques of `n` elements, 1 to `n`, whose
        // ends lie in the middle of a block and on both sides of its edges.
        // Each `make()` returns a new deque laid out that way.
        template<typename T, typename Check>
        void for_each_layout(Check&& check) {
            constexpr std::size_t size = detail::deque::block_size<T>;
            for (const std::size_t n : {0uz, 1uz, 4uz, size, size + 3}) {
                std::vector<T> values;
                for (std::size_t i = 0; i < n; ++i) {
                    values.push_back(element_of<T>(static_cast<int>(i) + 1));
                }
                for (const std::size_t offset : {0uz, 1uz, 7uz, size - 1}) {
                    for (const bool spare : {false, true}) {
                        SCOPED_TRACE(
                            ::testing::Message()
                            << "n " << n << ", offset " << offset
                            << ", spare " << spare
                        );
                        check(
                            [&] { return starting_at(offset, spare, values); },
                            n
                        );
                    }
                }
            }
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, value_and_allocator_types) {
        static_assert(std::is_same_v<int_deque::value_type, int>);
        static_assert(
            std::is_same_v<int_deque::allocator_type, std::allocator<int>>
        );
        static_assert(
            std::is_same_v<deque<int, fixed>::allocator_type, fixed>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, size_and_difference_types) {
        static_assert(std::is_same_v<int_deque::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_deque::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reference_and_pointer_types) {
        static_assert(std::is_same_v<int_deque::reference, int&>);
        static_assert(
            std::is_same_v<int_deque::const_reference, const int&>
        );
        static_assert(std::is_same_v<int_deque::pointer, int*>);
        static_assert(std::is_same_v<int_deque::const_pointer, const int*>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, iterators_are_random_access) {
        static_assert(std::ranges::random_access_range<int_deque>);
        static_assert(std::ranges::random_access_range<const int_deque>);
        static_assert(std::ranges::common_range<int_deque>);
        static_assert(!std::ranges::contiguous_range<int_deque>);
        static_assert(std::ranges::sized_range<const int_deque>);
        static_assert(
            std::is_same_v<
                int_deque::reverse_iterator,
                std::reverse_iterator<int_deque::iterator>
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pmr_alias) {
        static_assert(
            std::is_same_v<
                containers::pmr::deque<int>,
                deque<int, std::pmr::polymorphic_allocator<int>>
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_deque deq;

        EXPECT_TRUE(deq.empty());
        EXPECT_EQ(deq.size(), 0u);
        EXPECT_EQ(deq.begin(), deq.end());
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<int_deque>);

        SUCCEED();
    }

    TEST_F(constructor_tests, allocator_constructor__keeps_allocator) {
        struct allocation_stats stats;
        const deque<int, fixed> deq(fixed(&stats, 7));

        EXPECT_EQ(deq.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 0);
    }

    TEST_F(constructor_tests, count_constructor__value_initializes) {
        const int_deque deq(4);

        EXPECT_THAT(deq, ElementsAre(0, 0, 0, 0));
    }

    TEST_F(constructor_tests, count_constructor__is_explicit) {
        static_assert(!std::is_convertible_v<std::size_t, int_deque>);

        SUCCEED();
    }

    TEST_F(constructor_tests, count_value_constructor__copies_value) {
        const string_deque deq(3, "x");

        EXPECT_THAT(deq, ElementsAre("x", "x", "x"));
    }

    TEST_F(constructor_tests, count_value_constructor__not_iterators) {
        // Two ints are a count and a value, not an iterator pair.
        const int_deque deq(3, 7);

        EXPECT_THAT(deq, ElementsAre(7, 7, 7));
    }

    TEST_F(constructor_tests, iterator_constructor__forward) {
        const std::list<int> values{1, 2, 3};

        const int_deque deq(values.begin(), values.end());

        EXPECT_THAT(deq, ElementsAre(1, 2, 3));
    }

    TEST_F(constructor_tests, iterator_constructor__input) {
        auto input = input_of("4 5 6");

        const int_deque deq{
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        };

        EXPECT_THAT(deq, ElementsAre(4, 5, 6));
    }

    TEST_F(constructor_tests, initializer_list_constructor) {
        const int_deque deq{3, 1, 2};

        EXPECT_THAT(deq, ElementsAre(3, 1, 2));
        EXPECT_EQ(int_deque{5}.size(), 1u);
    }

    TEST_F(constructor_tests, from_range_constructor) {
        const int_deque from_list(std::from_range, std::list<int>{1, 2});
        const int_deque from_view(
            std::from_range,
            std::views::iota(0, 4) | std::views::filter([](int x) {
                return x % 2 == 0;
            })
        );

        EXPECT_THAT(from_list, ElementsAre(1, 2));
        EXPECT_THAT(from_view, ElementsAre(0, 2));
    }

    TEST_F(constructor_tests, copy_constructor__copies) {
        int_deque src_deq{1, 2, 3};

        const int_deque dst_deq = src_deq;

        EXPECT_EQ(dst_deq, src_deq);
        EXPECT_NE(&dst_deq.front(), &src_deq.front());
    }

    TEST_F(constructor_tests, copy_constructor__selects_allocator) {
        struct allocation_stats stats;
        const deque<int, fixed> src_deq({1, 2}, fixed(&stats, 1));

        const deque<int, fixed> dst_deq = src_deq;

        EXPECT_EQ(dst_deq.get_allocator().id, 101);
    }

    TEST_F(constructor_tests, copy_constructor__with_allocator) {
        struct allocation_stats stats;
        const deque<int, fixed> src_deq({1, 2}, fixed(&stats, 1));

        const deque<int, fixed> dst_deq(src_deq, fixed(&stats, 2));

        EXPECT_EQ(dst_deq.get_allocator().id, 2);
        EXPECT_THAT(dst_deq, ElementsAre(1, 2));
    }

    TEST_F(constructor_tests, move_constructor__steals_blocks) {
        int_deque src_deq{1, 2, 3};
        const int* const data = &src_deq.front();

        const int_deque dst_deq = std::move(src_deq);

        EXPECT_EQ(&dst_deq.front(), data);
        EXPECT_THAT(dst_deq, ElementsAre(1, 2, 3));
        EXPECT_TRUE(src_deq.empty());
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<int_deque>);
        static_assert(
            std::is_nothrow_move_constructible_v<deque<int, fixed>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__equal_allocator_steals) {
        struct allocation_stats stats;
        deque<int, fixed> src_deq({1, 2}, fixed(&stats, 1));
        const int* const data = &src_deq.front();

        const deque<int, fixed> dst_deq(
            std::move(src_deq),
            fixed(&stats, 1)
        );

        EXPECT_EQ(&dst_deq.front(), data);
        EXPECT_TRUE(src_deq.empty());
    }

    TEST_F(constructor_tests, move_constructor__unequal_allocator_moves) {
        struct allocation_stats stats;
        deque<std::string, fixed_string> src_deq(
            {"a", "b"},
            fixed_string(&stats, 1)
        );

        const deque<std::string, fixed_string> dst_deq(
            std::move(src_deq),
            fixed_string(&stats, 2)
        );

        EXPECT_THAT(dst_deq, ElementsAre("a", "b"));
        EXPECT_NE(&dst_deq.front(), &src_deq.front());
        EXPECT_EQ(src_deq.size(), 2u);
        EXPECT_EQ(dst_deq.get_allocator().id, 2);
    }

    TEST_F(constructor_tests, deduction_guides) {
        const std::list<double> values{1.0, 2.0};
        const deque from_iterators(values.begin(), values.end());
        const deque from_range(std::from_range, values);
        const deque from_list{1, 2, 3};

        static_assert(
            std::is_same_v<
                decltype(from_iterators),
                const deque<double>
            >
        );
        static_assert(
            std::is_same_v<decltype(from_range), const deque<double>>
        );
        static_assert(
            std::is_same_v<decltype(from_list), const deque<int>>
        );
        SUCCEED();
    }

    TEST_F(constructor_tests, never_move_or_assign_elements) {
        const deque<struct immovable> from_count(3);
        const std::vector<int> values{1, 2};
        const deque<struct immovable> from_iterators(
            values.begin(),
            values.end()
        );
        const deque<struct unassignable> from_list{{1}, {2}};
        const deque<struct unassignable> copy = from_list;

        EXPECT_EQ(from_count.back().value, 5);
        EXPECT_EQ(from_iterators.back().value, 2);
        EXPECT_EQ(copy.back().value, 2);
    }

    TEST_F(constructor_tests, move_constructor__keeps_iterators) {
        int_deque src_deq = starting_at<int>(block - 1, true, {1, 2, 3});
        const int_deque::iterator it = src_deq.begin() + 1;

        const int_deque dst_deq = std::move(src_deq);

        EXPECT_THAT(dst_deq, ElementsAre(1, 2, 3));
        EXPECT_EQ(&*it, &dst_deq[1]);
        EXPECT_EQ(dst_deq.begin() + 1, it);

        // The moved-from deque can be used again.
        src_deq.push_front(4);
        EXPECT_THAT(src_deq, ElementsAre(4));
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto value = std::make_shared<int>(42);

        {
            const deque<std::shared_ptr<int>> deq(3, value);

            EXPECT_EQ(value.use_count(), 4);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    TEST_F(destructor_tests, frees_blocks) {
        struct allocation_stats stats;

        {
            deque<int, fixed> deq(fixed(&stats, 1));
            for (int i = 0; i < 100; ++i) {
                deq.push_back(i);
            }
        }

        EXPECT_GT(stats.allocations, 1);
        EXPECT_EQ(stats.allocations, stats.deallocations);
        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(destructor_tests, is_not_trivial) {
        static_assert(!std::is_trivially_destructible_v<int_deque>);
        static_assert(std::is_nothrow_destructible_v<int_deque>);

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__into_smaller) {
        const string_deque src_deq{"a", "b", "c"};
        string_deque dst_deq{"x"};

        dst_deq = src_deq;

        EXPECT_EQ(dst_deq, src_deq);
    }

    TEST_F(operator_tests, copy_assignment__into_larger) {
        const string_deque src_deq{"a"};
        string_deque dst_deq{"x", "y", "z"};
        const std::string* const data = &dst_deq.front();

        dst_deq = src_deq;

        EXPECT_THAT(dst_deq, ElementsAre("a"));
        EXPECT_EQ(&dst_deq.front(), data);
    }

    TEST_F(operator_tests, copy_assignment__self) {
        string_deque deq{"a", "b"};
        const string_deque& vec_ref = deq;

        deq = vec_ref;

        EXPECT_THAT(deq, ElementsAre("a", "b"));
    }

    TEST_F(operator_tests, move_assignment__steals_blocks) {
        int_deque src_deq{1, 2};
        int_deque dst_deq{9, 9, 9};
        const int* const data = &src_deq.front();

        dst_deq = std::move(src_deq);

        EXPECT_EQ(&dst_deq.front(), data);
        EXPECT_THAT(dst_deq, ElementsAre(1, 2));
        EXPECT_TRUE(src_deq.empty());
    }

    TEST_F(operator_tests, move_assignment__self) {
        int_deque deq{1, 2};
        int_deque& vec_ref = deq;

        deq = std::move(vec_ref);

        EXPECT_THAT(deq, ElementsAre(1, 2));
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<int_deque>);
        static_assert(
            std::is_nothrow_move_assignable_v<
                deque<int, propagating>
            >
        );
        static_assert(
            !std::is_nothrow_move_assignable_v<deque<int, fixed>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_deque deq{9};

        deq = {1, 2, 3};

        EXPECT_THAT(deq, ElementsAre(1, 2, 3));
    }

    TEST_F(operator_tests, subscript__returns_element) {
        int_deque deq{1, 2, 3};

        deq[1] = 5;

        EXPECT_EQ(deq[1], 5);
        EXPECT_EQ(&deq[2], &deq.front() + 2);
        EXPECT_EQ(std::as_const(deq)[0], 1);
    }

    TEST_F(operator_tests, equality) {
        EXPECT_EQ((int_deque{1, 2}), (int_deque{1, 2}));
        EXPECT_NE((int_deque{1, 2}), (int_deque{1, 2, 3}));
        EXPECT_NE((int_deque{1, 2}), (int_deque{1, 3}));
        EXPECT_EQ(int_deque(), int_deque());
        static_assert(
            !std::equality_comparable<deque<struct unordered>>
        );
    }

    TEST_F(operator_tests, three_way__strong_ordering) {
        static_assert(
            std::is_same_v<
                decltype(int_deque() <=> int_deque()),
                std::strong_ordering
            >
        );

        EXPECT_TRUE((int_deque{1, 2} <=> int_deque{1, 3}) < 0);
        EXPECT_TRUE((int_deque{1, 2} <=> int_deque{1, 2, 0}) < 0);
        EXPECT_TRUE((int_deque{2} <=> int_deque{1, 9}) > 0);
        EXPECT_TRUE((int_deque{1} < int_deque{1, 0}));
    }

    TEST_F(operator_tests, three_way__weak_ordering) {
        const deque<struct less_only> lhs{{1}, {2}};
        const deque<struct less_only> rhs{{1}, {3}};

        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        EXPECT_EQ(lhs <=> rhs, std::weak_ordering::less);
        EXPECT_EQ(lhs <=> lhs, std::weak_ordering::equivalent);
        static_assert(
            !std::three_way_comparable<deque<struct unordered>>
        );
    }

    TEST_F(operator_tests, three_way__partial_ordering) {
        const double nan = std::numeric_limits<double>::quiet_NaN();

        EXPECT_EQ(
            (deque<double>{nan} <=> deque<double>{1.0}),
            std::partial_ordering::unordered
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, assign_count__grows_and_shrinks) {
        int_deque deq{1, 2};

        deq.assign(5, 7);

        EXPECT_THAT(deq, ElementsAre(7, 7, 7, 7, 7));

        deq.assign(2, 3);

        EXPECT_THAT(deq, ElementsAre(3, 3));
    }

    TEST_F(method_tests, assign_count__own_element) {
        string_deque deq{"a", "b", "c"};

        deq.assign(6, deq[1]);

        EXPECT_THAT(deq, ElementsAre("b", "b", "b", "b", "b", "b"));

        deq.assign(2, deq[5]);

        EXPECT_THAT(deq, ElementsAre("b", "b"));
    }

    TEST_F(method_tests, assign_iterators__forward_and_input) {
        int_deque deq{9, 9, 9, 9};
        const std::list<int> values{1, 2};

        deq.assign(values.begin(), values.end());

        EXPECT_THAT(deq, ElementsAre(1, 2));

        auto input = input_of("4 5 6 7 8");
        deq.assign(
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(deq, ElementsAre(4, 5, 6, 7, 8));

        auto shorter = input_of("1");
        deq.assign(
            std::istream_iterator<int>(shorter),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(deq, ElementsAre(1));
    }

    TEST_F(method_tests, assign_initializer_list_and_range) {
        int_deque deq;

        deq.assign({3, 2, 1});

        EXPECT_THAT(deq, ElementsAre(3, 2, 1));

        deq.assign_range(std::views::iota(5, 8));

        EXPECT_THAT(deq, ElementsAre(5, 6, 7));
    }

    TEST_F(method_tests, at__checks_bounds) {
        int_deque deq{1, 2};

        EXPECT_EQ(deq.at(1), 2);

        deq.at(0) = 5;

        EXPECT_EQ(deq[0], 5);
        EXPECT_THROW(static_cast<void>(deq.at(2)), std::out_of_range);
        EXPECT_THROW(
            static_cast<void>(std::as_const(deq).at(99)),
            std::out_of_range
        );
        EXPECT_THROW(static_cast<void>(int_deque().at(0)), std::out_of_range);
    }

    TEST_F(method_tests, front_and_back) {
        int_deque deq{1, 2, 3};

        EXPECT_EQ(deq.front(), 1);
        EXPECT_EQ(deq.back(), 3);
        EXPECT_EQ(&deq.back(), &deq.front() + 2);

        deq.back() = 9;

        EXPECT_EQ(deq[2], 9);
    }

    TEST_F(method_tests, iterators__walk_elements) {
        int_deque deq{1, 2, 3};

        EXPECT_EQ(&*deq.begin(), &deq.front());
        EXPECT_EQ(deq.end() - deq.begin(), 3);
        EXPECT_EQ(deq.cend(), deq.begin() + 3);
        EXPECT_THAT(
            int_deque(deq.rbegin(), deq.rend()),
            ElementsAre(3, 2, 1)
        );
        EXPECT_THAT(
            int_deque(deq.crbegin(), deq.crend()),
            ElementsAre(3, 2, 1)
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_deque&>().begin()),
                int_deque::const_iterator
            >
        );
    }

    TEST_F(method_tests, max_size__fits_pointer_differences) {
        EXPECT_LE(
            int_deque().max_size(),
            static_cast<std::size_t>(
                std::numeric_limits<std::ptrdiff_t>::max()
            ) / sizeof(int)
        );
        EXPECT_GT(int_deque().max_size(), 1u << 20);
    }

    TEST_F(method_tests, insert__positions) {
        int_deque deq{2, 4};

        const auto first = deq.insert(deq.begin(), 1);
        const auto middle = deq.insert(deq.begin() + 2, 3);
        const auto last = deq.insert(deq.end(), 5);

        EXPECT_THAT(deq, ElementsAre(1, 2, 3, 4, 5));
        EXPECT_EQ(first, deq.begin());
        EXPECT_EQ(middle, deq.begin() + 2);
        EXPECT_EQ(last, deq.begin() + 4);
    }

    TEST_F(method_tests, insert__moves_rvalue) {
        move_only_deque deq;
        deq.push_back(std::make_unique<int>(2));
        auto value = std::make_unique<int>(1);

        deq.insert(deq.begin(), std::move(value));

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(*deq[0], 1);
        EXPECT_EQ(*deq[1], 2);
    }

    TEST_F(method_tests, insert__own_element) {
        string_deque deq{"a", "b", "c"};

        deq.insert(deq.begin(), deq.back());

        EXPECT_THAT(deq, ElementsAre("c", "a", "b", "c"));

        deq.shrink_to_fit();
        deq.insert(deq.begin() + 1, deq[3]);

        EXPECT_THAT(deq, ElementsAre("c", "c", "a", "b", "c"));
    }

    TEST_F(method_tests, insert_count__both_paths) {
        int_deque deq{1, 5};

        deq.insert(deq.begin() + 1, 2, 3);

        EXPECT_THAT(deq, ElementsAre(1, 3, 3, 5));

        deq.shrink_to_fit();
        const auto it = deq.insert(deq.end(), 3, 7);

        EXPECT_THAT(deq, ElementsAre(1, 3, 3, 5, 7, 7, 7));
        EXPECT_EQ(it, deq.begin() + 4);
        const auto unchanged = deq.insert(deq.begin(), 0, 9);

        EXPECT_EQ(unchanged, deq.begin());
    }

    TEST_F(method_tests, insert_count__own_element) {
        string_deque deq{"a", "b"};

        deq.insert(deq.begin(), 2, deq[1]);

        EXPECT_THAT(deq, ElementsAre("b", "b", "a", "b"));

        deq.shrink_to_fit();
        deq.insert(deq.begin(), 2, deq[2]);

        EXPECT_THAT(deq, ElementsAre("a", "a", "b", "b", "a", "b"));
    }

    TEST_F(method_tests, insert_iterators__forward) {
        int_deque deq{1, 5};
        const std::forward_list<int> values{2, 3, 4};

        deq.insert(deq.begin() + 1, values.begin(), values.end());

        EXPECT_THAT(deq, ElementsAre(1, 2, 3, 4, 5));

        const auto it = deq.insert(deq.begin(), values.begin(), values.end());

        EXPECT_THAT(deq, ElementsAre(2, 3, 4, 1, 2, 3, 4, 5));
        EXPECT_EQ(it, deq.begin());
    }

    TEST_F(method_tests, insert_iterators__input) {
        int_deque deq{1, 5};
        auto input = input_of("2 3 4");

        const auto it = deq.insert(
            deq.begin() + 1,
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        );

        EXPECT_THAT(deq, ElementsAre(1, 2, 3, 4, 5));
        EXPECT_EQ(it, deq.begin() + 1);
    }

    TEST_F(method_tests, insert_initializer_list_and_range) {
        int_deque deq{1, 6};

        deq.insert(deq.begin() + 1, {2, 3});
        deq.insert_range(deq.begin() + 3, std::views::iota(4, 6));

        EXPECT_THAT(deq, ElementsAre(1, 2, 3, 4, 5, 6));
    }

    TEST_F(method_tests, emplace__constructs_in_place) {
        deque<std::pair<int, std::string>> deq;

        deq.emplace(deq.end(), 2, "b");
        deq.emplace(deq.begin(), 1, "a");

        EXPECT_EQ(deq[0], (std::pair<int, std::string>(1, "a")));
        EXPECT_EQ(deq[1], (std::pair<int, std::string>(2, "b")));
    }

    TEST_F(method_tests, emplace_back__returns_new_element) {
        string_deque deq;

        std::string& added = deq.emplace_back(3, 'z');

        EXPECT_EQ(added, "zzz");
        EXPECT_EQ(&added, &deq.back());
    }

    TEST_F(method_tests, push_back__own_element_while_growing) {
        string_deque deq{"a"};
        deq.shrink_to_fit();

        for (int i = 0; i < 6; ++i) {
            deq.push_back(deq.front());
        }

        EXPECT_THAT(deq, ::testing::Each("a"));
        EXPECT_EQ(deq.size(), 7u);
    }

    TEST_F(method_tests, push_back__copies_and_moves) {
        move_only_deque moved;
        auto value = std::make_unique<int>(1);

        moved.push_back(std::move(value));

        EXPECT_EQ(value, nullptr);

        string_deque copied;
        const std::string text = "t";
        copied.push_back(text);

        EXPECT_EQ(text, "t");
        EXPECT_THAT(copied, ElementsAre("t"));
    }

    TEST_F(method_tests, append_range) {
        int_deque deq{1};

        deq.append_range(std::list<int>{2, 3});
        deq.append_range(std::views::iota(4, 6));

        EXPECT_THAT(deq, ElementsAre(1, 2, 3, 4, 5));
    }

    TEST_F(method_tests, pop_back__removes_last) {
        const auto value = std::make_shared<int>(1);
        deque<std::shared_ptr<int>> deq{value, value};

        deq.pop_back();

        EXPECT_EQ(deq.size(), 1u);
        EXPECT_EQ(value.use_count(), 2);
    }

    TEST_F(method_tests, erase__one) {
        int_deque deq{1, 2, 3, 4};

        const auto it = deq.erase(deq.begin() + 1);

        EXPECT_THAT(deq, ElementsAre(1, 3, 4));
        EXPECT_EQ(*it, 3);

        const auto last = deq.erase(deq.end() - 1);

        EXPECT_EQ(last, deq.end());
    }

    TEST_F(method_tests, erase__range) {
        int_deque deq{1, 2, 3, 4, 5};

        const auto it = deq.erase(deq.begin() + 1, deq.begin() + 3);

        EXPECT_THAT(deq, ElementsAre(1, 4, 5));
        EXPECT_EQ(*it, 4);

        const auto none = deq.erase(deq.begin(), deq.begin());

        EXPECT_EQ(none, deq.begin());

        const auto all = deq.erase(deq.begin(), deq.end());

        EXPECT_EQ(all, deq.end());
        EXPECT_TRUE(deq.empty());
    }

    TEST_F(method_tests, erase__destroys_removed) {
        const auto value = std::make_shared<int>(1);
        deque<std::shared_ptr<int>> deq{value, value, value};

        deq.erase(deq.begin(), deq.begin() + 2);

        EXPECT_EQ(value.use_count(), 2);
    }

    TEST_F(method_tests, resize__grows_and_shrinks) {
        int_deque deq{1, 2};

        deq.resize(4);

        EXPECT_THAT(deq, ElementsAre(1, 2, 0, 0));

        deq.resize(6, 9);

        EXPECT_THAT(deq, ElementsAre(1, 2, 0, 0, 9, 9));

        deq.resize(1);

        EXPECT_THAT(deq, ElementsAre(1));
    }

    TEST_F(method_tests, resize__own_element_while_growing) {
        string_deque deq{"a", "b"};
        deq.shrink_to_fit();

        deq.resize(5, deq[1]);

        EXPECT_THAT(deq, ElementsAre("a", "b", "b", "b", "b"));
    }

    TEST_F(method_tests, swap__exchanges_blocks) {
        int_deque lhs{1, 2};
        int_deque rhs{3};
        const int* const lhs_data = &lhs.front();

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(3));
        EXPECT_THAT(rhs, ElementsAre(1, 2));
        EXPECT_EQ(&rhs.front(), lhs_data);
        static_assert(std::is_nothrow_swappable_v<int_deque>);
    }

    TEST_F(method_tests, push_front__own_element) {
        string_deque deq{"a", "b"};

        deq.push_front(deq.back());
        deq.push_front(deq.back());

        EXPECT_THAT(deq, ElementsAre("b", "b", "a", "b"));
    }

    TEST_F(method_tests, push_front__move_only) {
        move_only_deque deq;
        deq.push_front(std::make_unique<int>(2));
        deq.push_front(std::make_unique<int>(1));

        EXPECT_EQ(*deq[0], 1);
        EXPECT_EQ(*deq[1], 2);
    }

    TEST_F(method_tests, pop_front__keeps_references) {
        string_deque deq{"a", "b", "c"};
        const std::string& last = deq.back();

        deq.pop_front();
        deq.push_front("d");
        deq.pop_front();
        deq.pop_front();

        EXPECT_THAT(deq, ElementsAre("c"));
        EXPECT_EQ(&last, &deq.front());

        deq.pop_front();
        EXPECT_TRUE(deq.empty());
    }

    TEST_F(method_tests, prepend_range__keeps_order) {
        for_each_layout<std::string>([](const auto& make, std::size_t) {
            for (std::size_t count = 0; count <= 4; ++count) {
                const std::list<std::string> added(count, "9");
                string_deque deq = make();
                std::deque<std::string> expected(deq.begin(), deq.end());
                expected.insert(
                    expected.begin(),
                    added.begin(),
                    added.end()
                );

                deq.prepend_range(added);

                EXPECT_THAT(deq, ElementsAreArray(expected));
            }

            auto input = input_of("7 8");
            string_deque deq = make();
            std::deque<std::string> expected(deq.begin(), deq.end());
            expected.insert(expected.begin(), {"7", "8"});

            deq.prepend_range(std::views::istream<std::string>(input));

            EXPECT_THAT(deq, ElementsAreArray(expected));
        });
    }

    TEST_F(method_tests, insert_and_erase__every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            const string_deque original = make();
            const std::deque<std::string> values(
                original.begin(),
                original.end()
            );
            for (std::size_t i = 0; i <= n; ++i) {
                const auto pos = static_cast<std::ptrdiff_t>(i);

                string_deque deq = make();
                std::deque<std::string> expected = values;
                auto it = deq.insert(deq.begin() + pos, "x");
                expected.insert(expected.begin() + pos, "x");
                EXPECT_THAT(deq, ElementsAreArray(expected));
                EXPECT_EQ(it - deq.begin(), pos);

                deq = make();
                expected = values;
                it = deq.insert(deq.begin() + pos, 2, "y");
                expected.insert(expected.begin() + pos, 2, "y");
                EXPECT_THAT(deq, ElementsAreArray(expected));
                EXPECT_EQ(it - deq.begin(), pos);

                auto input = input_of("7 8 9");
                deq = make();
                expected = values;
                it = deq.insert_range(
                    deq.begin() + pos,
                    std::views::istream<std::string>(input)
                );
                expected.insert(expected.begin() + pos, {"7", "8", "9"});
                EXPECT_THAT(deq, ElementsAreArray(expected));
                EXPECT_EQ(it - deq.begin(), pos);

                for (std::size_t j = i; j <= n; ++j) {
                    const auto end = static_cast<std::ptrdiff_t>(j);
                    deq = make();
                    expected = values;
                    it = deq.erase(deq.begin() + pos, deq.begin() + end);
                    expected.erase(
                        expected.begin() + pos,
                        expected.begin() + end
                    );
                    EXPECT_THAT(deq, ElementsAreArray(expected));
                    EXPECT_EQ(it - deq.begin(), pos);
                }
            }
        });
    }

    TEST_F(method_tests, insert__own_element_every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            for (std::size_t from = 0; from < n; ++from) {
                for (std::size_t to = 0; to <= n; ++to) {
                    const auto pos = static_cast<std::ptrdiff_t>(to);
                    string_deque deq = make();
                    const std::string value = deq[from];
                    std::deque<std::string> expected(deq.begin(), deq.end());

                    deq.insert(deq.begin() + pos, deq[from]);
                    expected.insert(expected.begin() + pos, value);
                    EXPECT_THAT(deq, ElementsAreArray(expected));

                    deq = make();
                    expected.assign(deq.begin(), deq.end());
                    deq.insert(deq.begin() + pos, 3, deq[from]);
                    expected.insert(expected.begin() + pos, 3, value);
                    EXPECT_THAT(deq, ElementsAreArray(expected));
                }
            }
        });
    }

    TEST_F(method_tests, assign__every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            for (std::size_t count = 0; count <= 7; ++count) {
                const std::vector<std::string> values(count, "9");

                string_deque deq = make();
                deq.assign(count, "9");
                EXPECT_THAT(deq, ElementsAreArray(values));

                deq = make();
                deq.assign_range(values);
                EXPECT_THAT(deq, ElementsAreArray(values));

                if (n != 0) {
                    deq = make();
                    const std::string last = deq.back();
                    deq.assign(count, deq.back());
                    EXPECT_EQ(deq, string_deque(count, last));
                }
            }

            auto input = input_of("7 8 9");
            string_deque deq = make();
            deq.assign_range(std::views::istream<std::string>(input));
            EXPECT_THAT(deq, ElementsAre("7", "8", "9"));
        });
    }

    TEST_F(method_tests, append_range__needs_no_assignment) {
        deque<struct unassignable> deq{{1}};
        const std::vector<struct unassignable> values{{2}, {3}};

        deq.append_range(values);
        deq.prepend_range(values);
        deq.resize(6, {4});

        EXPECT_EQ(deq.front().value, 2);
        EXPECT_EQ(deq.back().value, 4);
    }

    TEST_F(method_tests, swap__keeps_iterators) {
        int_deque lhs = starting_at<int>(block - 1, true, {1, 2, 3});
        int_deque rhs{4};
        const int_deque::iterator it = lhs.begin() + 2;

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(4));
        EXPECT_THAT(rhs, ElementsAre(1, 2, 3));
        EXPECT_EQ(*it, 3);
        EXPECT_EQ(it + 1, rhs.end());
    }

    TEST_F(method_tests, growing__never_moves_elements) {
        // Elements that can't be moved, so this wouldn't compile otherwise.
        deque<struct immovable> deq;
        const struct immovable& middle = deq.emplace_back(0);
        for (int i = 1; i <= 1000; ++i) {
            deq.emplace_back(i);
            deq.emplace_front(-i);
        }
        deq.resize(3000);
        deq.shrink_to_fit();

        EXPECT_EQ(&middle, &deq[1000]);
        EXPECT_EQ(deq.front().value, -1000);
        EXPECT_EQ(deq[2000].value, 1000);
        EXPECT_EQ(deq.back().value, 5);
    }

    TEST_F(method_tests, push__one_end_many_times) {
        int_deque back;
        int_deque front;
        for (int i = 0; i < 100'000; ++i) {
            back.push_back(i);
            front.push_front(i);
        }

        EXPECT_TRUE(std::ranges::equal(back, std::views::iota(0, 100'000)));
        EXPECT_TRUE(
            std::ranges::equal(
                front | std::views::reverse,
                std::views::iota(0, 100'000)
            )
        );
    }

    TEST_F(method_tests, queue__reuses_blocks) {
        struct allocation_stats stats;
        deque<int, fixed> deq(fixed(&stats, 1));
        const int size = static_cast<int>(2 * block);
        for (int i = 0; i < size; ++i) {
            deq.push_back(i);
        }
        // Go once around first, so that the unused block exists.
        const auto forwards = [&] {
            for (int i = 0; i < size; ++i) {
                deq.push_back(deq.front());
                deq.pop_front();
            }
        };
        const auto backwards = [&] {
            for (int i = 0; i < size; ++i) {
                deq.push_front(deq.back());
                deq.pop_back();
            }
        };
        forwards();
        const std::ptrdiff_t live = stats.live;
        const int allocations = stats.allocations;

        for (int round = 0; round < 50; ++round) {
            forwards();
        }
        for (int round = 0; round < 50; ++round) {
            backwards();
        }

        EXPECT_EQ(stats.allocations, allocations);
        EXPECT_EQ(stats.live, live);
        EXPECT_TRUE(std::ranges::equal(deq, std::views::iota(0, size)));
    }

    TEST_F(method_tests, pop__frees_blocks) {
        struct allocation_stats stats;
        deque<int, fixed> deq(100 * block, 1, fixed(&stats, 1));
        const std::ptrdiff_t full = stats.live;

        while (deq.size() > block) {
            deq.pop_front();
            deq.pop_back();
        }

        EXPECT_LT(stats.live, full - static_cast<std::ptrdiff_t>(90 * block));
    }

    TEST_F(method_tests, block_edge__does_not_allocate_each_time) {
        struct allocation_stats stats;
        deque<int, fixed> deq(block, 1, fixed(&stats, 1));
        deq.push_back(2);
        const int allocations = stats.allocations;

        for (int i = 0; i < 100; ++i) {
            deq.pop_back();
            deq.push_back(i);
        }

        EXPECT_EQ(stats.allocations, allocations);
    }

    TEST_F(method_tests, shrink_to_fit__frees_unused_blocks) {
        struct allocation_stats stats;
        deque<int, fixed> deq(10 * block, 1, fixed(&stats, 1));
        deq.erase(deq.begin() + 3, deq.end());
        const int* const first = &deq.front();

        deq.shrink_to_fit();

        // One block, and a map of one slot and its end.
        EXPECT_EQ(stats.live, static_cast<std::ptrdiff_t>(block + 2));
        EXPECT_THAT(deq, ElementsAre(1, 1, 1));
        EXPECT_EQ(&deq.front(), first);

        deq.push_front(0);
        deq.push_back(2);
        EXPECT_THAT(deq, ElementsAre(0, 1, 1, 1, 2));

        deq.clear();
        deq.shrink_to_fit();
        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(method_tests, shrink_to_fit__every_layout) {
        for_each_layout<std::string>([](const auto& make, std::size_t) {
            const string_deque original = make();
            string_deque deq = make();

            deq.shrink_to_fit();
            EXPECT_EQ(deq, original);

            // The map has no room left at either end.
            deq.push_front("a");
            deq.push_back("b");
            EXPECT_EQ(deq.front(), "a");
            EXPECT_EQ(deq.back(), "b");
            EXPECT_TRUE(
                std::ranges::equal(
                    deq.begin() + 1,
                    deq.end() - 1,
                    original.begin(),
                    original.end()
                )
            );
        });
    }

    TEST_F(method_tests, end_methods__keep_references) {
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            string_deque deq = make();
            std::vector<const std::string*> places;
            for (const std::string& element : deq) {
                places.push_back(&element);
            }
            const std::vector<std::string> added(50, "9");

            deq.insert(deq.begin(), "9");
            deq.insert(deq.end(), "9");
            deq.prepend_range(added);
            deq.append_range(added);
            deq.insert_range(deq.begin(), added);
            deq.insert_range(deq.end(), added);
            deq.shrink_to_fit();
            deq.erase(deq.begin(), deq.begin() + 101);
            deq.erase(deq.end() - 101, deq.end());

            ASSERT_EQ(deq.size(), n);
            for (std::size_t i = 0; i < n; ++i) {
                EXPECT_EQ(&deq[i], places[i]);
            }
        });
    }

    TEST_F(method_tests, erase_at_ends__keeps_iterators) {
        int_deque deq(std::from_range, std::views::iota(0, 1000));
        const int_deque::iterator it = deq.begin() + 500;
        const int_deque::iterator end = deq.end();

        while (deq.size() > 501) {
            deq.pop_front();
        }
        EXPECT_EQ(*it, 500);
        EXPECT_EQ(it - deq.begin(), 1);
        EXPECT_EQ(end, deq.end());

        deq.erase(deq.begin());
        deq.erase(deq.begin() + 1, deq.end());
        EXPECT_EQ(it, deq.begin());
        EXPECT_EQ(it + 1, deq.end());
        EXPECT_EQ(*it, 500);
    }

    TEST_F(method_tests, middle__moves_the_shorter_side) {
        int_deque deq(std::from_range, std::views::iota(0, 100));
        const int* const first = &deq.front();
        const int* const last = &deq.back();

        deq.insert(deq.begin() + 10, -1);
        EXPECT_EQ(&deq.back(), last);
        deq.erase(deq.begin() + 10);
        EXPECT_EQ(&deq.back(), last);

        deq.insert(deq.end() - 10, 3, -1);
        EXPECT_EQ(&deq.front(), first);
        deq.erase(deq.end() - 13, deq.end() - 10);
        EXPECT_EQ(&deq.front(), first);
        EXPECT_TRUE(std::ranges::equal(deq, std::views::iota(0, 100)));
    }

    TEST_F(method_tests, insert_many__every_layout) {
        // Fewer and more elements than there are on either side.
        for_each_layout<std::string>([](const auto& make, std::size_t n) {
            const string_deque original = make();
            for (const std::size_t count : {1uz, 5uz, 16uz, 40uz}) {
                std::vector<std::string> added;
                for (std::size_t i = 0; i < count; ++i) {
                    added.push_back("+" + std::to_string(i));
                }
                for (std::size_t i = 0; i <= n; ++i) {
                    const auto pos = static_cast<std::ptrdiff_t>(i);
                    string_deque deq = make();
                    std::vector<std::string> expected(
                        original.begin(),
                        original.end()
                    );

                    const auto it = deq.insert_range(deq.begin() + pos, added);
                    expected.insert(
                        expected.begin() + pos,
                        added.begin(),
                        added.end()
                    );

                    EXPECT_THAT(deq, ElementsAreArray(expected));
                    EXPECT_EQ(it - deq.begin(), pos);
                }
            }
        });
    }

    TEST_F(method_tests, end__at_the_edge_of_a_block) {
        // The last block is full, so `end()` is in one that doesn't exist.
        int_deque deq(std::from_range, std::views::iota(0uz, 8 * block));
        deq.shrink_to_fit();
        int_deque::iterator it = deq.end();

        EXPECT_EQ(*--it, static_cast<int>(8 * block) - 1);
        EXPECT_EQ(++it, deq.end());
        EXPECT_EQ(*(it - 1), static_cast<int>(8 * block) - 1);
        EXPECT_EQ(deq.end()[-1], static_cast<int>(8 * block) - 1);
        EXPECT_EQ(*deq.rbegin(), static_cast<int>(8 * block) - 1);
    }

    // Compares a long run of random changes with the same ones made to a
    // `std::vector`, as libstdc++'s `std::deque` clears elements when it
    // inserts 0 copies of a value. Phases that mostly grow, then mostly
    // shrink, move the ends across many blocks.
    TEST_F(method_tests, random_operations__match_std_vector) {
        std::mt19937 random(42);
        string_deque deq;
        std::vector<std::string> expected;

        for (int step = 0; step < 20'000; ++step) {
            const std::string value(1 + random() % 40, 'a' + random() % 26);
            const auto pos = static_cast<std::ptrdiff_t>(
                random() % (expected.size() + 1)
            );
            const bool growing = step / 500 % 2 == 0;
            const std::size_t count = random() % (growing ? 40 : 10);

            switch (random() % 11) {
            case 0:
                deq.push_back(value);
                expected.push_back(value);
                break;
            case 1:
                deq.push_front(value);
                expected.insert(expected.begin(), value);
                break;
            case 2:
                if (!expected.empty()) {
                    deq.pop_back();
                    expected.pop_back();
                }
                break;
            case 3:
                if (!expected.empty()) {
                    deq.pop_front();
                    expected.erase(expected.begin());
                }
                break;
            case 4:
                deq.insert(deq.begin() + pos, value);
                expected.insert(expected.begin() + pos, value);
                break;
            case 5:
                deq.insert(deq.begin() + pos, count, value);
                expected.insert(expected.begin() + pos, count, value);
                break;
            case 6: {
                const std::vector<std::string> added(count, value);
                deq.prepend_range(added);
                expected.insert(expected.begin(), added.begin(), added.end());
                break;
            }
            case 7: {
                const std::vector<std::string> added(count, value);
                deq.append_range(added);
                expected.insert(expected.end(), added.begin(), added.end());
                break;
            }
            case 8:
                if (static_cast<std::size_t>(pos) < expected.size()) {
                    deq.erase(deq.begin() + pos);
                    expected.erase(expected.begin() + pos);
                }
                break;
            case 9: {
                const auto length = std::min<std::ptrdiff_t>(
                    random() % (growing ? 10 : 200),
                    std::ssize(expected) - pos
                );
                deq.erase(deq.begin() + pos, deq.begin() + pos + length);
                expected.erase(
                    expected.begin() + pos,
                    expected.begin() + pos + length
                );
                break;
            }
            default:
                if (random() % 8 == 0) {
                    deq.shrink_to_fit();
                }
                break;
            }

            ASSERT_TRUE(std::ranges::equal(deq, expected)) << step;
        }
    }

    // ── Allocator Tests ─────────────────────────────────────────────────────
    TEST_F(allocator_tests, copy_assignment__propagates) {
        struct allocation_stats stats;

        {
            const deque<int, propagating> src_deq(
                {1, 2},
                propagating(&stats, 1)
            );
            deque<int, propagating> dst_deq(
                {7, 8, 9},
                propagating(&stats, 2)
            );

            dst_deq = src_deq;

            EXPECT_EQ(dst_deq.get_allocator().id, 1);
            EXPECT_THAT(dst_deq, ElementsAre(1, 2));
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, copy_assignment__keeps_allocator) {
        struct allocation_stats stats;

        {
            const deque<int, fixed> src_deq(
                {1, 2},
                fixed(&stats, 1)
            );
            deque<int, fixed> dst_deq(fixed(&stats, 2));

            dst_deq = src_deq;

            EXPECT_EQ(dst_deq.get_allocator().id, 2);
            EXPECT_THAT(dst_deq, ElementsAre(1, 2));
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__propagates) {
        struct allocation_stats stats;

        {
            deque<int, propagating> src_deq(
                {1, 2},
                propagating(&stats, 1)
            );
            deque<int, propagating> dst_deq(
                {9},
                propagating(&stats, 2)
            );
            const int* const data = &src_deq.front();

            dst_deq = std::move(src_deq);

            EXPECT_EQ(dst_deq.get_allocator().id, 1);
            EXPECT_EQ(&dst_deq.front(), data);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__equal_allocator_steals) {
        struct allocation_stats stats;

        {
            deque<int, fixed> src_deq({1, 2}, fixed(&stats, 1));
            deque<int, fixed> dst_deq({9}, fixed(&stats, 1));
            const int* const data = &src_deq.front();

            dst_deq = std::move(src_deq);

            EXPECT_EQ(&dst_deq.front(), data);
            EXPECT_TRUE(src_deq.empty());
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__unequal_allocator_moves) {
        struct allocation_stats stats;

        {
            deque<int, fixed> src_deq({1, 2}, fixed(&stats, 1));
            deque<int, fixed> dst_deq({9}, fixed(&stats, 2));

            dst_deq = std::move(src_deq);

            EXPECT_EQ(dst_deq.get_allocator().id, 2);
            EXPECT_THAT(dst_deq, ElementsAre(1, 2));
            EXPECT_NE(&dst_deq.front(), &src_deq.front());
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        deque<int, propagating> lhs({1}, propagating(&stats, 1));
        deque<int, propagating> rhs({2}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        EXPECT_THAT(lhs, ElementsAre(2));
    }

    TEST_F(allocator_tests, swap__keeps_equal_allocators) {
        struct allocation_stats stats;
        deque<int, fixed> lhs({1}, fixed(&stats, 1));
        deque<int, fixed> rhs({2, 3}, fixed(&stats, 1));

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(2, 3));
        static_assert(
            !std::is_nothrow_swappable_v<deque<int, fixed>>
        );
        static_assert(
            std::is_nothrow_swappable_v<deque<int, propagating>>
        );
    }

    TEST_F(allocator_tests, polymorphic__reaches_elements) {
        // The allocator constructs each element, so a pmr string is given
        // the deque's memory resource.
        std::pmr::monotonic_buffer_resource resource;
        containers::pmr::deque<std::pmr::string> deq(&resource);

        deq.emplace_front("a string too long for the small buffer");
        deq.push_front("b");
        deq.resize(3);
        deq.insert(deq.begin() + 1, "c");
        deq.insert(deq.begin() + 1, 2, "d");

        EXPECT_THAT(
            deq,
            ElementsAre(
                "b",
                "d",
                "d",
                "c",
                "a string too long for the small buffer",
                ""
            )
        );
        for (const std::pmr::string& element : deq) {
            EXPECT_EQ(element.get_allocator().resource(), &resource);
        }
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            deque<int, fixed> deq(fixed(&stats, 1));
            for (int i = 0; i < 500; ++i) {
                deq.insert(deq.begin() + deq.size() / 2, i);
            }
            deq.resize(2000);
            deq.shrink_to_fit();
            deq.assign(5000, 1);
            deq.erase(deq.begin() + 10, deq.end());
            deq.shrink_to_fit();
            deq.insert(deq.begin(), 1000, 2);
            deq.push_front(3);
            deq.prepend_range(std::views::iota(0, 3000));
            deque<int, fixed> copy(deq, fixed(&stats, 3));
            copy = deq;
            copy = std::move(deq);
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    TEST_F(allocator_tests, fancy_pointers) {
        using fancy_deque = deque<int, struct fancy_allocator<int>>;
        static_assert(
            std::is_same_v<fancy_deque::pointer, fancy_pointer<int>>
        );

        fancy_deque deq{1, 2, 3};
        deq.push_front(0);
        deq.insert(deq.begin() + 2, 500, 7);
        deq.erase(deq.begin() + 2, deq.begin() + 502);
        deq.shrink_to_fit();
        const fancy_deque copy = deq;

        EXPECT_THAT(copy, ElementsAre(0, 1, 2, 3));
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    // Each check that throws must leave the deque exactly as it was, with
    // nothing leaked.

    TEST_F(exception_tests, push_back__copying_new_element_throws) {
        throwing::countdown = -1;
        deque<struct throwing> deq{1, 2};
        deq.shrink_to_fit();
        const struct throwing value(9);
        const int live = throwing::live;

        throwing::countdown = 1;

        EXPECT_THROW(deq.push_back(value), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_THAT(deq, ElementsAre(1, 2));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, resize__throws) {
        throwing::countdown = -1;
        deque<struct throwing> deq{1, 2};
        const int live = throwing::live;

        throwing::countdown = 3;

        EXPECT_THROW(deq.resize(6, throwing(5)), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_THAT(deq, ElementsAre(1, 2));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, insert_range__throws) {
        throwing::countdown = -1;
        deque<struct throwing> deq{1, 2};
        const deque<struct throwing> values{7, 8, 9};
        const int live = throwing::live;

        throwing::countdown = 2;

        EXPECT_THROW(
            deq.insert(deq.begin(), values.begin(), values.end()),
            std::runtime_error
        );
        throwing::countdown = -1;
        EXPECT_THAT(deq, ElementsAre(1, 2));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, length_error) {
        int_deque deq{1};

        EXPECT_THROW(
            deq.insert(deq.end(), deq.max_size(), 0),
            std::length_error
        );
        EXPECT_THROW(deq.resize(deq.max_size() + 1), std::length_error);
        EXPECT_THAT(deq, ElementsAre(1));
    }

    TEST_F(exception_tests, adding__every_layout) {
        // Throws at each copy or move in turn, until none is left to throw.
        using throwing_deque = deque<struct throwing>;
        const auto check = [](const auto& add) {
            for_each_layout<struct throwing>(
                [&](const auto& make, std::size_t) {
                    bool threw = true;
                    for (int countdown = 1; threw; ++countdown) {
                        throwing::countdown = -1;
                        throwing_deque deq = make();
                        const throwing_deque original = deq;
                        const int live = throwing::live;

                        throwing::countdown = countdown;
                        try {
                            add(deq);
                            threw = false;
                        } catch (const std::runtime_error&) {
                            EXPECT_EQ(deq, original);
                            EXPECT_EQ(throwing::live, live);
                        }
                        throwing::countdown = -1;
                    }
                }
            );
        };
        const std::vector<struct throwing> values{7, 8, 9};

        check([&](throwing_deque& deq) { deq.push_back(values[0]); });
        check([&](throwing_deque& deq) { deq.push_front(values[0]); });
        check([&](throwing_deque& deq) { deq.append_range(values); });
        check([&](throwing_deque& deq) { deq.prepend_range(values); });
        check([&](throwing_deque& deq) {
            deq.resize(deq.size() + 3, values[0]);
        });
        check([&](throwing_deque& deq) {
            deq.insert(deq.end(), 3, values[0]);
        });
    }

    TEST_F(exception_tests, changing__leaks_nothing) {
        // These may leave the elements in any valid state.
        using throwing_deque = deque<struct throwing>;
        const int live = throwing::live;
        const auto check = [](const auto& change) {
            for_each_layout<struct throwing>(
                [&](const auto& make, std::size_t) {
                    bool threw = true;
                    for (int countdown = 1; threw; ++countdown) {
                        throwing::countdown = -1;
                        throwing_deque deq = make();
                        const int others =
                            throwing::live - static_cast<int>(deq.size());

                        throwing::countdown = countdown;
                        try {
                            change(deq);
                            threw = false;
                        } catch (const std::runtime_error&) {
                        }
                        throwing::countdown = -1;
                        EXPECT_EQ(
                            throwing::live - others,
                            static_cast<int>(deq.size())
                        );
                    }
                }
            );
        };

        {
            const std::vector<struct throwing> values{7, 8, 9};

            check([&](throwing_deque& deq) {
                deq.insert(deq.begin(), values[0]);
            });
            check([&](throwing_deque& deq) {
                deq.insert_range(deq.begin(), values);
            });
            check([&](throwing_deque& deq) { deq.assign_range(values); });
            check([&](throwing_deque& deq) { deq.assign(4, values[0]); });
            check([&](throwing_deque& deq) {
                const auto size = std::ssize(deq);
                deq.insert_range(deq.begin() + size / 4, values);
                deq.insert_range(deq.end() - size / 4, values);
                deq.insert(deq.begin() + size / 2, values[0]);
                deq.erase(deq.begin() + size / 2);
            });
            check([](throwing_deque& deq) {
                if (!deq.empty()) {
                    deq.erase(deq.begin());
                }
            });
        }

        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, allocation_fails) {
        // Fails at each allocation in turn, until none is left to fail.
        using failing_deque = deque<int, struct failing_allocator<int>>;
        struct allocation_stats stats;
        int countdown = 0;
        const auto check = [&](const auto& add) {
            bool threw = true;
            for (int fail_at = 1; threw; ++fail_at) {
                failing_deque deq(
                    {1, 2, 3},
                    failing_allocator<int>(&stats, &countdown)
                );

                countdown = fail_at;
                try {
                    add(deq);
                    threw = false;
                } catch (const std::bad_alloc&) {
                    EXPECT_THAT(deq, ElementsAre(1, 2, 3));
                }
                countdown = 0;

                // The deque still works.
                deq.push_back(4);
                deq.push_front(0);
                EXPECT_EQ(deq.back(), 4);
                EXPECT_EQ(deq.front(), 0);
            }
            EXPECT_EQ(stats.live, 0);
        };
        const std::vector<int> values(20 * block, 7);

        check([&](failing_deque& deq) { deq.append_range(values); });
        check([&](failing_deque& deq) { deq.prepend_range(values); });
        check([&](failing_deque& deq) { deq.resize(values.size()); });
        check([&](failing_deque& deq) {
            deq.insert_range(deq.begin() + 1, values);
        });
        check([&](failing_deque& deq) {
            deq.insert_range(deq.begin() + 2, values);
        });
        check([&](failing_deque& deq) {
            for (std::size_t i = 0; i < 3 * block; ++i) {
                try {
                    deq.push_front(0);
                } catch (...) {
                    deq.erase(deq.begin(), deq.end() - 3);
                    throw;
                }
            }
        });
        check([&](failing_deque& deq) {
            auto input = input_of("7 8 9");
            deq.prepend_range(std::views::istream<int>(input));
        });
    }

    TEST_F(exception_tests, insert_middle__making_elements_throws) {
        // Making the new elements fails before any old one moves.
        throwing::countdown = -1;
        const std::vector<struct throwing> values{7, 8, 9};
        for (std::ptrdiff_t pos = 1; pos <= 3; ++pos) {
            deque<struct throwing> deq{1, 2, 3, 4};
            const int live = throwing::live;

            throwing::countdown = 3;
            EXPECT_THROW(
                deq.insert_range(deq.begin() + pos, values),
                std::runtime_error
            );
            throwing::countdown = 3;
            EXPECT_THROW(
                deq.insert(deq.begin() + pos, 3, values[0]),
                std::runtime_error
            );
            throwing::countdown = -1;

            EXPECT_THAT(deq, ElementsAre(1, 2, 3, 4));
            EXPECT_EQ(throwing::live, live);
        }
    }

    TEST_F(exception_tests, length_error__count_overflows) {
        // The new size would overflow, not just be too large.
        int_deque deq{1, 2, 3};
        const std::size_t huge = std::numeric_limits<std::size_t>::max() - 1;

        EXPECT_THROW(deq.insert(deq.begin(), huge, 1), std::length_error);
        EXPECT_THROW(deq.resize(huge), std::length_error);
        EXPECT_THAT(deq, ElementsAre(1, 2, 3));
        EXPECT_THROW(deq.assign(huge, 1), std::length_error);
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, builds_at_compile_time) {
        constexpr int sum = [] {
            int_deque deq;
            for (int i = 1; i <= 10; ++i) {
                deq.push_back(i);
            }
            deq.insert(deq.begin(), 2, deq.back());
            deq.erase(deq.begin() + 5);
            int total = 0;
            for (const int x : deq) {
                total += x;
            }
            return total;
        }();

        static_assert(sum == 55 + 20 - 4);

        SUCCEED();
    }

    TEST_F(constexpr_tests, sorts_and_compares_at_compile_time) {
        static_assert([] {
            int_deque deq{5, 3, 4, 1, 2};
            std::ranges::sort(deq);
            int_deque copy = deq;
            copy.resize(7, copy[0]);
            copy.shrink_to_fit();
            return deq == int_deque{1, 2, 3, 4, 5} &&
                copy == int_deque{1, 2, 3, 4, 5, 1, 1} &&
                deq < copy;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, nested_deques_at_compile_time) {
        // Elements that own memory, inserted from an element of the same
        // deque. A constant expression can't read freed memory or leak, so
        // this also checks the aliasing handling.
        static_assert([] {
            deque<int_deque> deq{{1}, {2, 2}};
            deq.shrink_to_fit();
            deq.insert(deq.begin(), deq[1]);
            deq.emplace_back(3, 7);
            deq.erase(deq.begin() + 1);
            return deq == deque<int_deque>{
                {2, 2},
                {2, 2},
                {7, 7, 7}
            };
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, both_ends_at_compile_time) {
        // Elements that own memory, so a leak or a double free doesn't
        // compile. Enough of them to grow and recentre the map.
        static_assert([] {
            deque<int_deque> deq;
            for (int i = 0; i < 100; ++i) {
                deq.emplace_back(1, i);
                deq.emplace_front(1, -i);
            }
            for (int i = 0; i < 300; ++i) {
                deq.push_back(deq.front());
                deq.pop_front();
            }
            deq.prepend_range(std::initializer_list<int_deque>{{7}, {8}});
            deq.pop_back();
            return deq.size() == 201 && deq[0][0] == 7 && deq[1][0] == 8;
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase__removes_matching) {
        int_deque deq{1, 2, 1, 3, 1};

        EXPECT_EQ(containers::erase(deq, 1), 3u);
        EXPECT_THAT(deq, ElementsAre(2, 3));
        EXPECT_EQ(containers::erase(deq, 7), 0u);
    }

    TEST_F(function_tests, erase_if__removes_matching) {
        int_deque deq{1, 2, 3, 4, 5, 6};

        EXPECT_EQ(
            containers::erase_if(deq, [](int x) { return x % 2 == 0; }),
            3u
        );
        EXPECT_THAT(deq, ElementsAre(1, 3, 5));
    }

    TEST_F(function_tests, swap__free_function) {
        int_deque lhs{1};
        int_deque rhs{2, 3};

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
} // namespace containers::deque_testing
