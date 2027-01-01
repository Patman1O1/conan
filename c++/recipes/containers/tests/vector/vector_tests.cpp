// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <expected>
#include <forward_list>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <mutex>
#include <new>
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
#include <containers/is_trivially_relocatable.hpp>
#include <containers/vector.hpp>

namespace containers::vector_testing {
    // ── `struct relocatable` Definition ─────────────────────────────────────
    // Opted in to being moved as raw bytes. Counts moves and live objects, and
    // the copy that brings `countdown` to 0 throws.
    struct relocatable {
        // ── Fields ──────────────────────────────────────────────────────────
        static inline int moves = 0;

        static inline int live = 0;

        // -1 never throws.
        static inline int countdown = -1;

        // Owns its value, so that sanitizers notice a lost or doubled one.
        std::unique_ptr<int> value;

        // ── Constructors ────────────────────────────────────────────────────
        relocatable(const int value) : value(std::make_unique<int>(value)) {
            if (value < 0) {
                throw std::runtime_error("relocatable");
            }
            ++live;
        }

        relocatable(const struct relocatable& other)
            : value(std::make_unique<int>(*other.value)) {
            if (countdown > 0 && --countdown == 0) {
                throw std::runtime_error("relocatable");
            }
            ++live;
        }

        relocatable(struct relocatable&& other) noexcept
            : value(std::move(other.value)) {
            ++moves;
            ++live;
        }

        // ── Destructor ──────────────────────────────────────────────────────
        ~relocatable() { --live; }

        // ── Operators ───────────────────────────────────────────────────────
        auto operator=(
            const struct relocatable& other
        ) -> struct relocatable& {
            *this->value = *other.value;
            return *this;
        }

        auto operator=(
            struct relocatable&& other
        ) noexcept -> struct relocatable& {
            this->value = std::move(other.value);
            ++moves;
            return *this;
        }
    };
} // namespace containers::vector_testing

template<>
inline constexpr bool containers::is_trivially_relocatable_v<
    containers::vector_testing::relocatable
> = true;

namespace containers::vector_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::vector;
    using containers::vector_error;
    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class allocator_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class relocation_tests : public ::testing::Test {
        protected:
            void SetUp() override {
                relocatable::moves = 0;
                relocatable::live = 0;
                relocatable::countdown = -1;
            }
        };

        class try_method_tests : public ::testing::Test {};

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

        // ── `struct limited_allocator` Definition ───────────────────────────
        // Throws `std::bad_alloc` when asked for more than `limit` elements.
        template<typename T>
        struct limited_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            // ── Fields ──────────────────────────────────────────────────────
            static constexpr std::size_t limit = 4;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const struct limited_allocator&,
                const struct limited_allocator&
            ) noexcept -> bool = default;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> T* {
                if (n > limit) {
                    throw std::bad_alloc();
                }
                return std::allocator<T>().allocate(n);
            }

            void deallocate(T* const ptr, const std::size_t n) noexcept {
                std::allocator<T>().deallocate(ptr, n);
            }
        };

        // ── `class class_pointer` Definition ────────────────────────────────
        // A pointer that is a class, like the ones for shared memory. It
        // never converts to or from a `T*` by itself, and using a null one to
        // reach an element fails the test.
        template<typename T>
        class class_pointer {
        private:
            // ── Fields ──────────────────────────────────────────────────────
            T* address_ = nullptr;

        public:
            // ── Type Aliases ────────────────────────────────────────────────
            using element_type = T;

            using difference_type = std::ptrdiff_t;

            // ── Constructors ────────────────────────────────────────────────
            class_pointer() noexcept = default;

            class_pointer(std::nullptr_t) noexcept {}

            explicit class_pointer(T* const address) noexcept
                : address_(address) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator->() const noexcept -> T* {
                EXPECT_NE(this->address_, nullptr);
                return this->address_;
            }

            [[nodiscard]]
            auto operator*() const noexcept -> T& {
                return *this->operator->();
            }

            [[nodiscard]]
            explicit operator bool() const noexcept {
                return this->address_ != nullptr;
            }

            [[nodiscard]]
            friend auto operator==(
                const class_pointer&,
                const class_pointer&
            ) noexcept -> bool = default;
        };

        // ── `struct class_pointer_allocator` Definition ─────────────────────
        // Hands out `class_pointer`s. `live` counts elements allocated and
        // not yet freed.
        template<typename T>
        struct class_pointer_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            using pointer = class_pointer<T>;

            // ── Fields ──────────────────────────────────────────────────────
            static inline std::ptrdiff_t live = 0;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const struct class_pointer_allocator&,
                const struct class_pointer_allocator&
            ) noexcept -> bool = default;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> pointer {
                live += static_cast<std::ptrdiff_t>(n);
                return pointer(std::allocator<T>().allocate(n));
            }

            void deallocate(const pointer ptr, const std::size_t n) noexcept {
                live -= static_cast<std::ptrdiff_t>(n);
                std::allocator<T>().deallocate(ptr.operator->(), n);
            }
        };

        // ── `struct throws_int` Definition ──────────────────────────────────
        // Throws something that isn't a `std::exception`.
        struct throws_int {
            // ── Constructors ────────────────────────────────────────────────
            explicit throws_int(const int value) { throw value; }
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

        // ── `struct unassignable` Definition ────────────────────────────────
        // Can be copied, but not assigned to.
        struct unassignable {
            // ── Fields ──────────────────────────────────────────────────────
            const int value;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const struct unassignable&,
                const struct unassignable&
            ) noexcept -> bool = default;
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a vector of itself while still incomplete, as `std::vector`
        // allows.
        struct tree {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            vector<struct tree> children;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_vector = vector<int>;

        using string_vector = vector<std::string>;

        using limited_vector = vector<int, struct limited_allocator<int>>;

        using throwing_vector = vector<struct throwing>;

        using move_only_vector = vector<std::unique_ptr<int>>;

        using propagating = struct test_allocator<int, true>;

        using fixed = struct test_allocator<int, false>;

        using fixed_string = struct test_allocator<std::string, false>;

        template<typename T>
        using class_pointer_vector =
            vector<T, struct class_pointer_allocator<T>>;

        // ── Functions ───────────────────────────────────────────────────────
        // A single-pass range of `values`, so code paths for input-only
        // iterators get tested.
        [[nodiscard]]
        auto input_of(const std::string& values) -> std::istringstream {
            return std::istringstream(values);
        }

        // The values of `vec`'s elements, to compare without making more
        // elements, which would be counted.
        template<typename Allocator>
        [[nodiscard]]
        auto values_of(
            const vector<struct relocatable, Allocator>& vec
        ) -> std::vector<int> {
            std::vector<int> values;
            for (const struct relocatable& element : vec) {
                values.push_back(*element.value);
            }
            return values;
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, value_and_allocator_types) {
        static_assert(std::is_same_v<int_vector::value_type, int>);
        static_assert(
            std::is_same_v<int_vector::allocator_type, std::allocator<int>>
        );
        static_assert(
            std::is_same_v<vector<int, fixed>::allocator_type, fixed>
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

    TEST_F(type_alias_tests, iterators_are_contiguous) {
        static_assert(std::contiguous_iterator<int_vector::iterator>);
        static_assert(std::contiguous_iterator<int_vector::const_iterator>);
        static_assert(std::ranges::contiguous_range<int_vector>);
        static_assert(std::ranges::sized_range<const int_vector>);
        static_assert(
            std::is_same_v<
                int_vector::reverse_iterator,
                std::reverse_iterator<int*>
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
        EXPECT_EQ(vec.data(), nullptr);
        EXPECT_EQ(vec.begin(), vec.end());
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<int_vector>);

        SUCCEED();
    }

    TEST_F(constructor_tests, allocator_constructor__keeps_allocator) {
        struct allocation_stats stats;
        const vector<int, fixed> vec(fixed(&stats, 7));

        EXPECT_EQ(vec.get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 0);
    }

    TEST_F(constructor_tests, count_constructor__value_initializes) {
        const int_vector vec(4);

        EXPECT_THAT(vec, ElementsAre(0, 0, 0, 0));
        EXPECT_EQ(vec.capacity(), 4u);
    }

    TEST_F(constructor_tests, count_constructor__immovable_elements) {
        const vector<std::mutex> vec(3);

        EXPECT_EQ(vec.size(), 3u);
        EXPECT_EQ(vec.capacity(), 3u);
        EXPECT_TRUE(vector<std::mutex>(0).empty());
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
        EXPECT_NE(dst_vec.data(), src_vec.data());
        EXPECT_EQ(dst_vec.capacity(), 3u);
    }

    TEST_F(constructor_tests, copy_constructor__selects_allocator) {
        struct allocation_stats stats;
        const vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));

        const vector<int, fixed> dst_vec = src_vec;

        EXPECT_EQ(dst_vec.get_allocator().id, 101);
    }

    TEST_F(constructor_tests, copy_constructor__with_allocator) {
        struct allocation_stats stats;
        const vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));

        const vector<int, fixed> dst_vec(src_vec, fixed(&stats, 2));

        EXPECT_EQ(dst_vec.get_allocator().id, 2);
        EXPECT_THAT(dst_vec, ElementsAre(1, 2));
    }

    TEST_F(constructor_tests, move_constructor__steals_buffer) {
        int_vector src_vec{1, 2, 3};
        const int* const data = src_vec.data();

        const int_vector dst_vec = std::move(src_vec);

        EXPECT_EQ(dst_vec.data(), data);
        EXPECT_THAT(dst_vec, ElementsAre(1, 2, 3));
        EXPECT_TRUE(src_vec.empty());
        EXPECT_EQ(src_vec.capacity(), 0u);
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<int_vector>);
        static_assert(
            std::is_nothrow_move_constructible_v<vector<int, fixed>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__equal_allocator_steals) {
        struct allocation_stats stats;
        vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));
        const int* const data = src_vec.data();

        const vector<int, fixed> dst_vec(std::move(src_vec), fixed(&stats, 1));

        EXPECT_EQ(dst_vec.data(), data);
        EXPECT_TRUE(src_vec.empty());
    }

    TEST_F(constructor_tests, move_constructor__unequal_allocator_moves) {
        struct allocation_stats stats;
        vector<std::string, fixed_string> src_vec(
            {"a", "b"},
            fixed_string(&stats, 1)
        );

        const vector<std::string, fixed_string> dst_vec(
            std::move(src_vec),
            fixed_string(&stats, 2)
        );

        EXPECT_THAT(dst_vec, ElementsAre("a", "b"));
        EXPECT_NE(dst_vec.data(), src_vec.data());
        EXPECT_EQ(src_vec.size(), 2u);
        EXPECT_EQ(dst_vec.get_allocator().id, 2);
    }

    TEST_F(constructor_tests, never_assign_elements) {
        using allocator = struct test_allocator<struct unassignable, false>;
        using unassignable_vector = vector<struct unassignable, allocator>;
        struct allocation_stats stats;
        const allocator alloc(&stats, 1);
        const std::list<int> values{1, 2};
        auto input = input_of("1 2");
        const auto to_element = std::views::transform([](const int x) {
            return unassignable{x};
        });

        const unassignable_vector from_list({{1}, {2}}, alloc);
        const unassignable_vector from_iterators(
            from_list.begin(),
            from_list.end(),
            alloc
        );
        const unassignable_vector from_range(
            std::from_range,
            values | to_element,
            alloc
        );
        const unassignable_vector from_input(
            std::from_range,
            std::views::istream<int>(input) | to_element,
            alloc
        );
        unassignable_vector copy(from_list);
        const unassignable_vector moved(
            std::move(copy),
            allocator(&stats, 2)
        );

        EXPECT_THAT(from_list, ElementsAre(unassignable{1}, unassignable{2}));
        EXPECT_EQ(from_iterators, from_list);
        EXPECT_EQ(from_range, from_list);
        EXPECT_EQ(from_input, from_list);
        EXPECT_EQ(moved, from_list);
    }

    TEST_F(constructor_tests, deduction_guides) {
        const std::list<double> values{1.0, 2.0};
        const vector from_iterators(values.begin(), values.end());
        const vector from_range(std::from_range, values);
        const vector from_list{1, 2, 3};

        static_assert(
            std::is_same_v<decltype(from_iterators), const vector<double>>
        );
        static_assert(
            std::is_same_v<decltype(from_range), const vector<double>>
        );
        static_assert(std::is_same_v<decltype(from_list), const vector<int>>);
        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        const auto value = std::make_shared<int>(42);

        {
            const vector<std::shared_ptr<int>> vec(3, value);

            EXPECT_EQ(value.use_count(), 4);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    TEST_F(destructor_tests, frees_buffer) {
        struct allocation_stats stats;

        {
            vector<int, fixed> vec(fixed(&stats, 1));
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
        const std::string* const data = dst_vec.data();

        dst_vec = src_vec;

        EXPECT_THAT(dst_vec, ElementsAre("a"));
        EXPECT_EQ(dst_vec.data(), data);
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
        const int* const data = src_vec.data();

        dst_vec = std::move(src_vec);

        EXPECT_EQ(dst_vec.data(), data);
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
            std::is_nothrow_move_assignable_v<vector<int, propagating>>
        );
        static_assert(!std::is_nothrow_move_assignable_v<vector<int, fixed>>);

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
        EXPECT_EQ(&vec[2], vec.data() + 2);
        EXPECT_EQ(std::as_const(vec)[0], 1);
    }

    TEST_F(operator_tests, equality) {
        EXPECT_EQ((int_vector{1, 2}), (int_vector{1, 2}));
        EXPECT_NE((int_vector{1, 2}), (int_vector{1, 2, 3}));
        EXPECT_NE((int_vector{1, 2}), (int_vector{1, 3}));
        EXPECT_EQ(int_vector(), int_vector());
        static_assert(!std::equality_comparable<vector<struct unordered>>);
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
        const vector<struct less_only> lhs{{1}, {2}};
        const vector<struct less_only> rhs{{1}, {3}};

        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        EXPECT_EQ(lhs <=> rhs, std::weak_ordering::less);
        EXPECT_EQ(lhs <=> lhs, std::weak_ordering::equivalent);
        static_assert(!std::three_way_comparable<vector<struct unordered>>);
    }

    TEST_F(operator_tests, three_way__partial_ordering) {
        const double nan = std::numeric_limits<double>::quiet_NaN();

        EXPECT_EQ(
            (vector<double>{nan} <=> vector<double>{1.0}),
            std::partial_ordering::unordered
        );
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

    TEST_F(method_tests, front_back_data) {
        int_vector vec{1, 2, 3};

        EXPECT_EQ(vec.front(), 1);
        EXPECT_EQ(vec.back(), 3);
        EXPECT_EQ(&vec.front(), vec.data());
        EXPECT_EQ(&vec.back(), vec.data() + 2);

        vec.back() = 9;

        EXPECT_EQ(vec[2], 9);
    }

    TEST_F(method_tests, iterators__walk_elements) {
        int_vector vec{1, 2, 3};

        EXPECT_EQ(vec.begin(), vec.data());
        EXPECT_EQ(vec.end() - vec.begin(), 3);
        EXPECT_EQ(vec.cend(), vec.data() + 3);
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
                const int*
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

        const int* const data = vec.data();
        vec.reserve(4);

        EXPECT_EQ(vec.capacity(), 10u);
        EXPECT_EQ(vec.data(), data);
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
        EXPECT_EQ(vec.data(), nullptr);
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
        vector<std::pair<int, std::string>> vec;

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

    TEST_F(method_tests, append_range__never_assigns_elements) {
        vector<struct unassignable> vec{{1}};
        vec.reserve(3);
        const std::list<struct unassignable> values{{2}, {3}};

        vec.append_range(values);
        vec.append_range(values);

        EXPECT_EQ(vec.size(), 5u);
        EXPECT_EQ(vec[2].value, 3);
        EXPECT_EQ(vec[4].value, 3);
    }

    TEST_F(method_tests, pop_back__removes_last) {
        const auto value = std::make_shared<int>(1);
        vector<std::shared_ptr<int>> vec{value, value};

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
        vector<std::shared_ptr<int>> vec{value, value, value};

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
        const int* const lhs_data = lhs.data();

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(3));
        EXPECT_THAT(rhs, ElementsAre(1, 2));
        EXPECT_EQ(rhs.data(), lhs_data);
        static_assert(std::is_nothrow_swappable_v<int_vector>);
    }

    // ── Allocator Tests ─────────────────────────────────────────────────────
    TEST_F(allocator_tests, copy_assignment__propagates) {
        struct allocation_stats stats;

        {
            const vector<int, propagating> src_vec(
                {1, 2},
                propagating(&stats, 1)
            );
            vector<int, propagating> dst_vec(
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
            const vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));
            vector<int, fixed> dst_vec(fixed(&stats, 2));

            dst_vec = src_vec;

            EXPECT_EQ(dst_vec.get_allocator().id, 2);
            EXPECT_THAT(dst_vec, ElementsAre(1, 2));
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__propagates) {
        struct allocation_stats stats;

        {
            vector<int, propagating> src_vec({1, 2}, propagating(&stats, 1));
            vector<int, propagating> dst_vec({9}, propagating(&stats, 2));
            const int* const data = src_vec.data();

            dst_vec = std::move(src_vec);

            EXPECT_EQ(dst_vec.get_allocator().id, 1);
            EXPECT_EQ(dst_vec.data(), data);
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__equal_allocator_steals) {
        struct allocation_stats stats;

        {
            vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));
            vector<int, fixed> dst_vec({9}, fixed(&stats, 1));
            const int* const data = src_vec.data();

            dst_vec = std::move(src_vec);

            EXPECT_EQ(dst_vec.data(), data);
            EXPECT_TRUE(src_vec.empty());
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, move_assignment__unequal_allocator_moves) {
        struct allocation_stats stats;

        {
            vector<int, fixed> src_vec({1, 2}, fixed(&stats, 1));
            vector<int, fixed> dst_vec({9}, fixed(&stats, 2));

            dst_vec = std::move(src_vec);

            EXPECT_EQ(dst_vec.get_allocator().id, 2);
            EXPECT_THAT(dst_vec, ElementsAre(1, 2));
            EXPECT_NE(dst_vec.data(), src_vec.data());
        }

        EXPECT_EQ(stats.live, 0);
    }

    TEST_F(allocator_tests, swap__propagates) {
        struct allocation_stats stats;
        vector<int, propagating> lhs({1}, propagating(&stats, 1));
        vector<int, propagating> rhs({2}, propagating(&stats, 2));

        swap(lhs, rhs);

        EXPECT_EQ(lhs.get_allocator().id, 2);
        EXPECT_EQ(rhs.get_allocator().id, 1);
        EXPECT_THAT(lhs, ElementsAre(2));
    }

    TEST_F(allocator_tests, swap__keeps_equal_allocators) {
        struct allocation_stats stats;
        vector<int, fixed> lhs({1}, fixed(&stats, 1));
        vector<int, fixed> rhs({2, 3}, fixed(&stats, 1));

        lhs.swap(rhs);

        EXPECT_THAT(lhs, ElementsAre(2, 3));
        static_assert(!std::is_nothrow_swappable_v<vector<int, fixed>>);
        static_assert(std::is_nothrow_swappable_v<vector<int, propagating>>);
    }

    TEST_F(allocator_tests, every_operation__frees_everything) {
        struct allocation_stats stats;

        {
            vector<int, fixed> vec(fixed(&stats, 1));
            for (int i = 0; i < 50; ++i) {
                vec.insert(vec.begin() + vec.size() / 2, i);
            }
            vec.resize(200);
            vec.shrink_to_fit();
            vec.assign(500, 1);
            vec.erase(vec.begin() + 10, vec.end());
            vec.shrink_to_fit();
            vec.insert(vec.begin(), 100, 2);
            vector<int, fixed> copy(vec, fixed(&stats, 3));
            copy = vec;
        }

        EXPECT_EQ(stats.live, 0);
        EXPECT_EQ(stats.allocations, stats.deallocations);
    }

    TEST_F(allocator_tests, class_pointer__types) {
        using class_vector = class_pointer_vector<int>;

        static_assert(
            std::is_same_v<class_vector::pointer, class_pointer<int>>
        );
        static_assert(
            std::is_same_v<
                class_vector::const_pointer,
                class_pointer<const int>
            >
        );

        // As with `std::vector`, `data()` is a plain pointer all the same.
        static_assert(
            std::is_same_v<
                decltype(std::declval<class_vector&>().data()),
                int*
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const class_vector&>().data()),
                const int*
            >
        );

        SUCCEED();
    }

    TEST_F(allocator_tests, class_pointer__empty) {
        class_pointer_vector<int> vec;
        const class_pointer_vector<int>& view = vec;

        EXPECT_EQ(vec.data(), nullptr);
        EXPECT_EQ(view.data(), nullptr);
        EXPECT_EQ(vec.begin(), vec.end());
        EXPECT_EQ(view.begin(), view.end());

        vec.clear();
        vec.shrink_to_fit();
        vec.resize(0);
        vec.assign(0, 1);
        class_pointer_vector<int> copy(vec);
        copy = vec;
        copy.swap(vec);
        class_pointer_vector<int> moved(std::move(copy));
        moved = std::move(vec);

        EXPECT_TRUE(moved.empty());
        EXPECT_EQ(class_pointer_allocator<int>::live, 0);
    }

    TEST_F(allocator_tests, class_pointer__constructors) {
        using class_vector = class_pointer_vector<std::string>;

        {
            const std::list<std::string> source = {"a", "b"};
            std::istringstream input = input_of("a b");

            EXPECT_THAT(class_vector(2), ElementsAre("", ""));
            EXPECT_THAT(class_vector(2, "a"), ElementsAre("a", "a"));
            EXPECT_THAT(
                class_vector(source.begin(), source.end()),
                ElementsAre("a", "b")
            );
            EXPECT_THAT(
                class_vector(
                    std::from_range,
                    std::views::istream<std::string>(input)
                ),
                ElementsAre("a", "b")
            );

            class_vector vec = {"a", "b"};
            const class_vector copy(vec);
            const std::string* const data = vec.data();
            const class_vector moved(std::move(vec));

            EXPECT_THAT(copy, ElementsAre("a", "b"));
            EXPECT_THAT(moved, ElementsAre("a", "b"));
            EXPECT_EQ(moved.data(), data);
        }

        EXPECT_EQ(class_pointer_allocator<std::string>::live, 0);
    }

    TEST_F(allocator_tests, class_pointer__modifiers) {
        {
            const std::list<std::string> source = {"x", "y"};
            class_pointer_vector<std::string> vec;

            vec.push_back("b");
            vec.emplace_back("d");
            vec.emplace(vec.begin(), "a");
            EXPECT_THAT(vec, ElementsAre("a", "b", "d"));

            // Inserting in the middle, with room and without.
            vec.reserve(10);
            vec.emplace(vec.begin() + 2, "c");
            vec.insert(vec.begin(), 2, "z");
            vec.insert_range(vec.begin() + 1, source);
            EXPECT_THAT(
                vec,
                ElementsAre("z", "x", "y", "z", "a", "b", "c", "d")
            );
            vec.shrink_to_fit();
            vec.insert(vec.begin() + 1, 2, vec.back());
            EXPECT_EQ(vec[1], "d");
            EXPECT_EQ(vec[2], "d");

            vec.erase(vec.begin(), vec.begin() + 6);
            vec.erase(vec.begin() + 1);
            vec.append_range(source);
            EXPECT_THAT(vec, ElementsAre("a", "c", "d", "x", "y"));
            vec.pop_back();
            vec.resize(2);
            vec.resize(3);
            vec.resize(4, "e");
            EXPECT_THAT(vec, ElementsAre("a", "c", "", "e"));
            EXPECT_EQ(vec.at(1), "c");
            EXPECT_EQ(vec.front(), "a");

            // Assigning within the capacity, then past it.
            vec.assign(2, "f");
            EXPECT_THAT(vec, ElementsAre("f", "f"));
            vec.assign_range(source);
            EXPECT_THAT(vec, ElementsAre("x", "y"));
            vec.assign(50, "g");
            EXPECT_THAT(vec, ::testing::SizeIs(50));
            vec.shrink_to_fit();
            vec.assign_range(std::vector<std::string>(60, "h"));
            EXPECT_EQ(vec.back(), "h");
            vec = {"i"};

            class_pointer_vector<std::string> other = {"j", "k"};
            vec.swap(other);
            EXPECT_THAT(vec, ElementsAre("j", "k"));
            EXPECT_THAT(other, ElementsAre("i"));
            EXPECT_TRUE(vec.try_push_back("l").has_value());
            EXPECT_GT(vec, other);
        }

        EXPECT_EQ(class_pointer_allocator<std::string>::live, 0);
    }

    TEST_F(allocator_tests, class_pointer__element_throws) {
        throwing::live = 0;
        throwing::countdown = -1;

        {
            class_pointer_vector<struct throwing> vec;
            vec.reserve(3);
            for (int i = 0; i < 3; ++i) {
                vec.emplace_back(i);
            }

            // Growing copies the elements, and the second copy throws.
            throwing::countdown = 2;
            EXPECT_THROW(vec.emplace_back(3), std::runtime_error);
            throwing::countdown = -1;

            EXPECT_THAT(
                vec,
                ElementsAre(throwing(0), throwing(1), throwing(2))
            );
            EXPECT_EQ(throwing::live, 3);
        }

        EXPECT_EQ(throwing::live, 0);
        EXPECT_EQ(class_pointer_allocator<struct throwing>::live, 0);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    // Each check that throws must leave the vector exactly as it was: same
    // size, capacity, buffer and elements, with nothing leaked.
    TEST_F(exception_tests, push_back__copying_old_elements_throws) {
        throwing::countdown = -1;
        vector<struct throwing> vec{1, 2, 3};
        vec.shrink_to_fit();
        const struct throwing* const data = vec.data();
        const int live = throwing::live;

        // The first copy is the new element; the third copies an old one.
        throwing::countdown = 3;

        EXPECT_THROW(vec.push_back(4), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_EQ(vec.data(), data);
        EXPECT_EQ(vec.capacity(), 3u);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, push_back__copying_new_element_throws) {
        throwing::countdown = -1;
        vector<struct throwing> vec{1, 2};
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
        vector<struct throwing> vec{1, 2, 3, 4};
        const struct throwing* const data = vec.data();
        const int live = throwing::live;

        throwing::countdown = 3;

        EXPECT_THROW(vec.reserve(100), std::runtime_error);
        throwing::countdown = -1;
        EXPECT_EQ(vec.data(), data);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4));
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, resize__throws) {
        throwing::countdown = -1;
        vector<struct throwing> vec{1, 2};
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
        vector<struct throwing> vec{1, 2, 3};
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
        vector<struct throwing> vec{1, 2};
        vec.reserve(10);
        const vector<struct throwing> values{7, 8, 9};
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
        vector<struct counted_moves> vec;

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

    TEST_F(exception_tests, length_error__count_overflows) {
        // The new size would overflow, not just be too large.
        int_vector vec{1, 2, 3};
        const std::size_t huge = std::numeric_limits<std::size_t>::max() - 1;

        EXPECT_THROW(vec.insert(vec.begin(), huge, 1), std::length_error);
        EXPECT_THROW(vec.resize(huge), std::length_error);
        EXPECT_THROW(vec.assign(huge, 1), std::length_error);
        EXPECT_THROW(int_vector(huge, 1), std::length_error);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
    }

    TEST_F(exception_tests, count_constructor__throws) {
        throwing::countdown = -1;
        const int live = throwing::live;
        {
            const struct throwing value = 1;
            throwing::countdown = 2;

            EXPECT_THROW(
                vector<struct throwing>(3, value),
                std::runtime_error
            );
        }

        EXPECT_EQ(throwing::live, live);
        throwing::countdown = -1;
    }

    // ── Relocation Tests ────────────────────────────────────────────────────
    TEST_F(relocation_tests, trait) {
        struct deleter {
            std::string name;
            void operator()(int* const ptr) const { delete ptr; }
        };

        static_assert(is_trivially_relocatable_v<int>);
        static_assert(is_trivially_relocatable_v<std::unique_ptr<int>>);
        static_assert(is_trivially_relocatable_v<std::unique_ptr<int[]>>);
        static_assert(is_trivially_relocatable_v<struct relocatable>);
#ifdef __GLIBCXX__
        static_assert(!is_trivially_relocatable_v<std::string>);
#endif
        static_assert(
            !is_trivially_relocatable_v<std::unique_ptr<int, struct deleter>>
        );
    }

    TEST_F(relocation_tests, growing__never_moves_elements) {
        {
            vector<struct relocatable> vec;
            for (int i = 0; i < 20; ++i) {
                vec.emplace_back(i);
            }
            vec.reserve(100);
            vec.shrink_to_fit();
            vec.emplace(vec.begin() + 1, 99);

            EXPECT_EQ(vec.size(), 21u);
            EXPECT_EQ(*vec[0].value, 0);
            EXPECT_EQ(*vec[1].value, 99);
            EXPECT_EQ(*vec[20].value, 19);
            EXPECT_EQ(relocatable::live, 21);
            EXPECT_EQ(relocatable::moves, 0);
        }
        EXPECT_EQ(relocatable::live, 0);
    }

    TEST_F(relocation_tests, insert_and_erase__never_move_elements) {
        {
            const std::list<struct relocatable> more{7, 8};
            vector<struct relocatable> vec{1, 2, 3, 4};
            vec.reserve(20);

            vec.emplace(vec.begin() + 1, 5);
            EXPECT_THAT(values_of(vec), ElementsAre(1, 5, 2, 3, 4));
            vec.insert(vec.begin(), 2, 6);
            EXPECT_THAT(values_of(vec), ElementsAre(6, 6, 1, 5, 2, 3, 4));
            vec.insert(vec.end() - 1, more.begin(), more.end());
            EXPECT_THAT(values_of(vec), ElementsAre(6, 6, 1, 5, 2, 3, 7, 8, 4));
            vec.erase(vec.begin() + 1, vec.begin() + 4);
            EXPECT_THAT(values_of(vec), ElementsAre(6, 2, 3, 7, 8, 4));
            vec.erase(vec.begin());
            vec.erase(vec.end() - 1);
            EXPECT_THAT(values_of(vec), ElementsAre(2, 3, 7, 8));

            EXPECT_EQ(relocatable::live, 6);
            EXPECT_EQ(relocatable::moves, 0);
        }
        EXPECT_EQ(relocatable::live, 0);
    }

    TEST_F(relocation_tests, insert__own_element) {
        vector<struct relocatable> vec{1, 2, 3};
        vec.reserve(20);

        vec.insert(vec.begin(), vec[2]);
        EXPECT_THAT(values_of(vec), ElementsAre(3, 1, 2, 3));
        vec.insert(vec.begin() + 1, 2, vec[2]);
        EXPECT_THAT(values_of(vec), ElementsAre(3, 2, 2, 1, 2, 3));
    }

    TEST_F(relocation_tests, insert__throws) {
        {
            const std::list<struct relocatable> more{7, 8, 9};
            vector<struct relocatable> vec{1, 2, 3};
            vec.reserve(20);

            EXPECT_THROW(vec.emplace(vec.begin(), -1), std::runtime_error);
            EXPECT_THAT(values_of(vec), ElementsAre(1, 2, 3));

            // The first copy is the one kept aside.
            relocatable::countdown = 3;
            EXPECT_THROW(
                vec.insert(vec.begin() + 1, 3, vec[0]),
                std::runtime_error
            );
            EXPECT_THAT(values_of(vec), ElementsAre(1, 2, 3));

            relocatable::countdown = 3;
            EXPECT_THROW(
                vec.insert(vec.begin() + 1, more.begin(), more.end()),
                std::runtime_error
            );
            EXPECT_THAT(values_of(vec), ElementsAre(1, 2, 3));

            // The same while growing.
            vec.shrink_to_fit();
            relocatable::countdown = 2;
            EXPECT_THROW(
                vec.insert(vec.begin() + 1, more.begin(), more.end()),
                std::runtime_error
            );
            EXPECT_THAT(values_of(vec), ElementsAre(1, 2, 3));
            EXPECT_EQ(relocatable::live, 6);
        }
        EXPECT_EQ(relocatable::live, 0);
    }

    // Short strings are stored in the string itself, which goes wrong if their
    // bytes are moved but they point at themselves.
    TEST_F(relocation_tests, short_strings) {
        string_vector vec{"a", "b", "a string too long to be inline"};
        vec.reserve(20);
        vec.insert(vec.begin() + 1, "c");
        vec.erase(vec.begin());
        vec.shrink_to_fit();
        vec.emplace_back("d");

        EXPECT_THAT(
            vec,
            ElementsAre("c", "b", "a string too long to be inline", "d")
        );
    }

    // Another allocator may want to see every construction.
    TEST_F(relocation_tests, other_allocator__moves_elements) {
        struct allocation_stats stats;
        using allocator = struct test_allocator<struct relocatable, false>;
        {
            vector<struct relocatable, allocator> vec(allocator(&stats, 1));
            vec.emplace_back(1);
            vec.emplace_back(2);
            vec.reserve(20);
            vec.erase(vec.begin());

            EXPECT_THAT(values_of(vec), ElementsAre(2));
            EXPECT_GT(relocatable::moves, 0);
        }
        EXPECT_EQ(relocatable::live, 0);
    }

    TEST_F(relocation_tests, unique_ptr_elements) {
        move_only_vector vec;
        for (int i = 0; i < 10; ++i) {
            vec.insert(vec.begin() + vec.size() / 2, std::make_unique<int>(i));
        }
        vec.erase(vec.begin() + 2, vec.begin() + 8);
        vec.shrink_to_fit();
        vec.push_back(std::move(vec[0]));

        ASSERT_EQ(vec.size(), 5u);
        EXPECT_EQ(vec[0], nullptr);
        EXPECT_EQ(*vec[1], 3);
        EXPECT_EQ(*vec[2], 2);
        EXPECT_EQ(*vec[3], 0);
        EXPECT_EQ(*vec[4], 1);
    }

    TEST_F(relocation_tests, copying_bytes__every_source) {
        const int source[]{1, 2, 3};
        const volatile int volatile_source[]{1, 2, 3};
        const short converted[]{1, 2, 3};

        int_vector vec(std::begin(source), std::end(source));
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        vec.insert(vec.begin() + 1, std::begin(source), std::end(source));
        EXPECT_THAT(vec, ElementsAre(1, 1, 2, 3, 2, 3));
        vec.assign(std::begin(source), std::end(source));
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        vec.append_range(source);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 1, 2, 3));
        vec.assign(std::begin(converted), std::end(converted));
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        vec.insert(
            vec.begin(),
            std::begin(volatile_source),
            std::end(volatile_source)
        );
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 1, 2, 3));
        vec.append_range(std::span<const int>());
        vec.assign_range(std::span<const int>());
        EXPECT_TRUE(vec.empty());
    }

    // ── Try Method Tests ────────────────────────────────────────────────────
    TEST_F(try_method_tests, every_one_is_noexcept) {
        using vec_t = throwing_vector;
        using it = const struct throwing*;
        using list = std::initializer_list<struct throwing>;
        using value = struct throwing;

        static_assert([]<typename V = vec_t>() {
            return requires(
                V& v,
                const V& cv,
                it p,
                list il,
                const value& x,
                value&& r,
                std::size_t n,
                bool (*pred)(const value&)
            ) {
                { V::try_make(n, x) } noexcept;
                { V::try_make(il) } noexcept;
                { v.try_assign(n, x) } noexcept;
                { v.try_assign(p, p) } noexcept;
                { v.try_assign(il) } noexcept;
                { v.try_assign(cv) } noexcept;
                { v.try_assign(std::move(v)) } noexcept;
                { v.try_assign_range(cv) } noexcept;
                { v.try_at(n) } noexcept;
                { cv.try_at(n) } noexcept;
                { v.try_reserve(n) } noexcept;
                { v.try_shrink_to_fit() } noexcept;
                { v.try_insert(p, x) } noexcept;
                { v.try_insert(p, std::move(r)) } noexcept;
                { v.try_insert(p, n, x) } noexcept;
                { v.try_insert(p, p, p) } noexcept;
                { v.try_insert(p, il) } noexcept;
                { v.try_insert_range(p, cv) } noexcept;
                { v.try_emplace(p, 1) } noexcept;
                { v.try_emplace_back(1) } noexcept;
                { v.try_push_back(x) } noexcept;
                { v.try_push_back(std::move(r)) } noexcept;
                { v.try_append_range(cv) } noexcept;
                { v.try_erase(p) } noexcept;
                { v.try_erase(p, p) } noexcept;
                { v.try_resize(n) } noexcept;
                { v.try_resize(n, x) } noexcept;
                { containers::try_erase(v, x) } noexcept;
                { containers::try_erase_if(v, pred) } noexcept;
            };
        }());

        SUCCEED();
    }

    TEST_F(try_method_tests, try_make__every_constructor) {
        const int_vector source{1, 2, 3};
        const std::list<int> range{4, 5};
        int_vector moved{6};

        EXPECT_THAT(int_vector::try_make().value(), ElementsAre());
        EXPECT_THAT(int_vector::try_make(2).value(), ElementsAre(0, 0));
        EXPECT_THAT(int_vector::try_make(2, 7).value(), ElementsAre(7, 7));
        EXPECT_THAT(
            int_vector::try_make({2, 7, 8}).value(),
            ElementsAre(2, 7, 8)
        );
        EXPECT_THAT(
            int_vector::try_make(range.begin(), range.end()).value(),
            ElementsAre(4, 5)
        );
        EXPECT_THAT(
            int_vector::try_make(std::from_range, range).value(),
            ElementsAre(4, 5)
        );
        EXPECT_THAT(
            int_vector::try_make(source).value(),
            ElementsAre(1, 2, 3)
        );
        EXPECT_THAT(
            int_vector::try_make(std::move(moved)).value(),
            ElementsAre(6)
        );
    }

    TEST_F(try_method_tests, try_make__uses_allocator) {
        // `std::expected` asks whether the vector has a default constructor,
        // which must not be an error when its allocator has none.
        static_assert(!std::is_default_constructible_v<vector<int, fixed>>);
        static_assert(std::is_default_constructible_v<int_vector>);

        struct allocation_stats stats;
        const fixed alloc(&stats, 7);

        const auto vec = vector<int, fixed>::try_make({1, 2}, alloc);

        ASSERT_TRUE(vec.has_value());
        EXPECT_EQ(vec->get_allocator().id, 7);
        EXPECT_EQ(stats.allocations, 1);
    }

    TEST_F(try_method_tests, try_make__reports_each_error) {
        throwing::countdown = -1;
        const std::size_t huge = std::numeric_limits<std::size_t>::max() - 1;
        const int live = throwing::live;
        {
            const throwing_vector source{1, 2, 3};
            throwing::countdown = 2;

            EXPECT_EQ(
                throwing_vector::try_make(source).error(),
                vector_error::element_threw
            );
        }

        EXPECT_EQ(throwing::live, live);
        throwing::countdown = -1;
        EXPECT_EQ(
            int_vector::try_make(huge, 1).error(),
            vector_error::too_long
        );
        EXPECT_EQ(
            limited_vector::try_make(5).error(),
            vector_error::out_of_memory
        );
    }

    TEST_F(try_method_tests, success__does_what_the_throwing_one_does) {
        const std::list<int> range{8, 9};
        int_vector vec;

        EXPECT_TRUE(vec.try_reserve(20).has_value());
        EXPECT_EQ(vec.capacity(), 20u);
        EXPECT_TRUE(vec.try_push_back(1).has_value());
        EXPECT_EQ(*vec.try_emplace_back(2).value(), 2);
        EXPECT_TRUE(vec.try_append_range(range).has_value());
        EXPECT_THAT(vec, ElementsAre(1, 2, 8, 9));

        EXPECT_EQ(vec.try_insert(vec.begin(), 5).value(), vec.begin());
        EXPECT_EQ(
            vec.try_insert(vec.end(), 2, 6).value(),
            vec.begin() + 5
        );
        EXPECT_THAT(vec, ElementsAre(5, 1, 2, 8, 9, 6, 6));
        EXPECT_EQ(vec.try_erase(vec.begin()).value(), vec.begin());
        const auto after = vec.try_erase(vec.begin() + 1, vec.end());
        EXPECT_EQ(after.value(), vec.end());
        EXPECT_THAT(vec, ElementsAre(1));

        EXPECT_TRUE(
            vec.try_insert(vec.end(), range.begin(), range.end()).has_value()
        );
        EXPECT_TRUE(vec.try_insert(vec.begin(), {3, 4}).has_value());
        EXPECT_TRUE(vec.try_insert_range(vec.begin(), range).has_value());
        EXPECT_EQ(*vec.try_emplace(vec.begin() + 1, 0).value(), 0);
        EXPECT_THAT(vec, ElementsAre(8, 0, 9, 3, 4, 1, 8, 9));

        EXPECT_TRUE(vec.try_resize(2).has_value());
        EXPECT_TRUE(vec.try_resize(3, 7).has_value());
        EXPECT_TRUE(vec.try_shrink_to_fit().has_value());
        EXPECT_THAT(vec, ElementsAre(8, 0, 7));
        EXPECT_EQ(vec.capacity(), 3u);
    }

    TEST_F(try_method_tests, try_assign__every_overload) {
        const std::list<int> range{8, 9};
        const int_vector source{1, 2, 3};
        int_vector moved{6};
        int_vector vec;

        EXPECT_TRUE(vec.try_assign(2, 7).has_value());
        EXPECT_THAT(vec, ElementsAre(7, 7));
        EXPECT_TRUE(vec.try_assign(range.begin(), range.end()).has_value());
        EXPECT_THAT(vec, ElementsAre(8, 9));
        EXPECT_TRUE(vec.try_assign({4, 5}).has_value());
        EXPECT_THAT(vec, ElementsAre(4, 5));
        EXPECT_TRUE(vec.try_assign(source).has_value());
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        EXPECT_TRUE(vec.try_assign(std::move(moved)).has_value());
        EXPECT_THAT(vec, ElementsAre(6));
        EXPECT_TRUE(vec.try_assign_range(range).has_value());
        EXPECT_THAT(vec, ElementsAre(8, 9));
        EXPECT_TRUE(vec.try_assign({}).has_value());
        EXPECT_TRUE(vec.empty());
    }

    TEST_F(try_method_tests, move_only_elements) {
        move_only_vector vec;

        EXPECT_TRUE(vec.try_push_back(std::make_unique<int>(1)).has_value());
        EXPECT_TRUE(
            vec.try_insert(vec.begin(), std::make_unique<int>(2)).has_value()
        );
        EXPECT_TRUE(vec.try_emplace_back(new int(3)).has_value());

        ASSERT_EQ(vec.size(), 3u);
        EXPECT_EQ(*vec[0], 2);
        EXPECT_EQ(*vec[1], 1);
        EXPECT_EQ(*vec[2], 3);
    }

    TEST_F(try_method_tests, try_at__refers_to_element) {
        int_vector vec{1, 2};
        const int_vector& view = vec;

        vec.try_at(1)->get() = 5;

        EXPECT_THAT(vec, ElementsAre(1, 5));
        EXPECT_EQ(&view.try_at(0)->get(), vec.data());
        EXPECT_FALSE(vec.try_at(2).has_value());
        EXPECT_FALSE(view.try_at(2).has_value());
        EXPECT_FALSE(int_vector().try_at(0).has_value());
    }

    TEST_F(try_method_tests, too_long__leaves_vector_unchanged) {
        int_vector vec{1, 2, 3};
        const int* const data = vec.data();
        const std::size_t huge = std::numeric_limits<std::size_t>::max() - 1;

        EXPECT_EQ(vec.try_reserve(huge).error(), vector_error::too_long);
        EXPECT_EQ(vec.try_resize(huge).error(), vector_error::too_long);
        EXPECT_EQ(vec.try_resize(huge, 1).error(), vector_error::too_long);
        EXPECT_EQ(vec.try_assign(huge, 1).error(), vector_error::too_long);
        EXPECT_EQ(
            vec.try_insert(vec.begin(), huge, 1).error(),
            vector_error::too_long
        );
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
        EXPECT_EQ(vec.data(), data);
    }

    TEST_F(try_method_tests, out_of_memory__leaves_vector_unchanged) {
        const std::list<int> range{5, 6};
        limited_vector vec{1, 2, 3, 4};
        const int* const data = vec.data();
        constexpr auto error = vector_error::out_of_memory;

        EXPECT_EQ(vec.try_push_back(5).error(), error);
        EXPECT_EQ(vec.try_emplace_back(5).error(), error);
        EXPECT_EQ(vec.try_emplace(vec.begin(), 5).error(), error);
        EXPECT_EQ(vec.try_insert(vec.begin(), 5).error(), error);
        EXPECT_EQ(vec.try_insert_range(vec.begin(), range).error(), error);
        EXPECT_EQ(vec.try_append_range(range).error(), error);
        EXPECT_EQ(vec.try_assign({1, 2, 3, 4, 5}).error(), error);
        EXPECT_EQ(vec.try_reserve(5).error(), error);
        EXPECT_EQ(vec.try_resize(5).error(), error);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4));
        EXPECT_EQ(vec.data(), data);
    }

    TEST_F(try_method_tests, out_of_memory__keeps_argument) {
        // The new buffer is allocated before the argument is moved from.
        using string_allocator = struct limited_allocator<std::string>;
        vector<std::string, string_allocator> vec(4);
        std::string value = "still here";

        EXPECT_FALSE(vec.try_push_back(std::move(value)).has_value());
        EXPECT_EQ(value, "still here");
    }

    TEST_F(try_method_tests, element_threw__growing_changes_nothing) {
        throwing::countdown = -1;
        throwing_vector vec{1, 2, 3};
        vec.shrink_to_fit();
        const struct throwing value(9);
        const int live = throwing::live;

        for (int fail_at = 1; fail_at <= 4; ++fail_at) {
            throwing::countdown = fail_at;
            EXPECT_EQ(
                vec.try_push_back(value).error(),
                vector_error::element_threw
            ) << "fail_at = " << fail_at;

            throwing::countdown = fail_at;
            EXPECT_EQ(
                vec.try_insert(vec.begin() + 1, value).error(),
                vector_error::element_threw
            ) << "fail_at = " << fail_at;

            throwing::countdown = -1;
            EXPECT_THAT(vec, ElementsAre(1, 2, 3));
            EXPECT_EQ(vec.capacity(), 3u);
            EXPECT_EQ(throwing::live, live);
        }
    }

    TEST_F(try_method_tests, element_threw__in_place_leaks_nothing) {
        throwing::countdown = -1;
        const int live = throwing::live;
        {
            throwing_vector vec{1, 2, 3};
            const throwing_vector source{7, 8, 9};
            vec.reserve(10);

            throwing::countdown = 2;
            EXPECT_EQ(
                vec.try_assign(source).error(),
                vector_error::element_threw
            );
            throwing::countdown = 3;
            EXPECT_EQ(
                vec.try_insert(vec.begin(), source[0]).error(),
                vector_error::element_threw
            );
            throwing::countdown = 1;
            EXPECT_EQ(
                vec.try_erase(vec.begin()).error(),
                vector_error::element_threw
            );
            throwing::countdown = -1;
            EXPECT_EQ(
                throwing::live - live,
                static_cast<int>(vec.size() + source.size())
            );
        }

        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(try_method_tests, element_threw__not_an_exception_class) {
        vector<struct throws_int> vec;

        EXPECT_EQ(
            vec.try_emplace_back(42).error(),
            vector_error::element_threw
        );
        EXPECT_TRUE(vec.empty());
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    // Raw bytes can't be copied in a constant expression.
    TEST_F(constexpr_tests, relocatable_elements) {
        static_assert([] {
            move_only_vector vec;
            for (int i = 0; i < 5; ++i) {
                vec.push_back(std::make_unique<int>(i));
            }
            vec.reserve(20);
            vec.insert(vec.begin() + 1, std::make_unique<int>(10));
            vec.erase(vec.begin() + 2);
            return vec.size() == 5 && *vec[0] == 0 && *vec[1] == 10 &&
                *vec[2] == 2 && *vec[4] == 4;
        }());

        SUCCEED();
    }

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
            vector<int_vector> vec{{1}, {2, 2}};
            vec.shrink_to_fit();
            vec.insert(vec.begin(), vec[1]);
            vec.emplace_back(3, 7);
            vec.erase(vec.begin() + 1);
            return vec == vector<int_vector>{{2, 2}, {2, 2}, {7, 7, 7}};
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, try_methods_at_compile_time) {
        static_assert([] {
            int_vector vec = int_vector::try_make({1, 2, 3}).value();
            return vec.try_push_back(4).has_value() &&
                *vec.try_insert(vec.begin(), 0).value() == 0 &&
                vec.try_at(4)->get() == 4 &&
                !vec.try_at(5).has_value() &&
                containers::try_erase(vec, 2).value() == 1 &&
                vec == int_vector{0, 1, 3, 4};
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

    TEST_F(function_tests, try_erase__removes_matching) {
        int_vector vec{1, 2, 1, 3, 4};

        EXPECT_EQ(containers::try_erase(vec, 1).value(), 2u);
        EXPECT_EQ(
            containers::try_erase_if(
                vec,
                [](const int x) { return x % 2 == 0; }
            ).value(),
            2u
        );
        EXPECT_THAT(vec, ElementsAre(3));
    }

    TEST_F(function_tests, try_erase_if__predicate_throws) {
        int_vector vec{1, 2, 3};

        const auto removed = containers::try_erase_if(
            vec,
            [](const int x) -> bool {
                if (x == 2) {
                    throw std::runtime_error("predicate");
                }
                return false;
            }
        );

        EXPECT_EQ(removed.error(), vector_error::element_threw);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3));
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
} // namespace containers::vector_testing
