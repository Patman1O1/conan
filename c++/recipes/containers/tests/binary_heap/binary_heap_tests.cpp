// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <bit>
#include <deque>
#include <format>
#include <functional>
#include <iterator>
#include <memory>
#include <numeric>
#include <queue>
#include <random>
#include <ranges>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/binary_heap.hpp>

namespace containers::binary_heap_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::binary_heap;
    using containers::vector;
    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class deduction_guide_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // Runs with each kind of container that a heap may adapt.
        template<typename Container>
        class container_tests : public ::testing::Test {};

        class complexity_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── `struct test_allocator` Definition ──────────────────────────────
        // Two allocators are equal only when they have the same id, so tests
        // can tell them apart. It never follows its container.
        template<typename T>
        struct test_allocator {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = T;

            using is_always_equal = std::false_type;

            // ── Fields ──────────────────────────────────────────────────────
            // Elements allocated and not yet freed.
            static inline std::ptrdiff_t live = 0;

            int id;

            // ── Constructors ────────────────────────────────────────────────
            explicit test_allocator(const int id) noexcept : id(id) {}

            template<typename U>
            test_allocator(const struct test_allocator<U>& other) noexcept
                : id(other.id) {}

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const struct test_allocator&,
                const struct test_allocator&
            ) noexcept -> bool = default;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto allocate(const std::size_t n) -> T* {
                live += static_cast<std::ptrdiff_t>(n);
                return std::allocator<T>().allocate(n);
            }

            void deallocate(T* const ptr, const std::size_t n) noexcept {
                live -= static_cast<std::ptrdiff_t>(n);
                std::allocator<T>().deallocate(ptr, n);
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

            // ── Constructors ────────────────────────────────────────────────
            throwing(const int value) : value(value) { ++live; }

            throwing(const struct throwing& other) : value(other.value) {
                if (countdown > 0 && --countdown == 0) {
                    throw std::runtime_error("throwing");
                }
                ++live;
            }

            throwing(struct throwing&& other) noexcept
                : value(std::exchange(other.value, 0)) {
                ++live;
            }

            // ── Destructor ──────────────────────────────────────────────────
            ~throwing() { --live; }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct throwing&
            ) -> struct throwing& = default;

            auto operator=(
                struct throwing&& other
            ) noexcept -> struct throwing& {
                this->value = std::exchange(other.value, 0);
                return *this;
            }

            [[nodiscard]]
            friend auto operator<=>(
                const struct throwing&,
                const struct throwing&
            ) noexcept = default;
        };

        // ── `struct counted_less` Definition ────────────────────────────────
        // Counts its calls in an int that all of its copies share.
        struct counted_less {
            // ── Fields ──────────────────────────────────────────────────────
            int* calls;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            auto operator()(const int lhs, const int rhs) const -> bool {
                ++*this->calls;
                return lhs < rhs;
            }
        };

        // ── `struct either_way` Definition ──────────────────────────────────
        // Orders ints up or down, so tests can see which comparator a heap
        // has.
        struct either_way {
            // ── Fields ──────────────────────────────────────────────────────
            bool least_first = false;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            constexpr auto operator()(
                const int lhs,
                const int rhs
            ) const -> bool {
                return this->least_first ? rhs < lhs : lhs < rhs;
            }
        };

        // ── `struct pointee_less` Definition ────────────────────────────────
        struct pointee_less {
            // ── Operators ───────────────────────────────────────────────────
            template<typename Pointer>
            [[nodiscard]]
            constexpr auto operator()(
                const Pointer& lhs,
                const Pointer& rhs
            ) const -> bool {
                return *lhs < *rhs;
            }
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a heap of itself while still incomplete.
        struct tree {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            binary_heap<struct tree> children;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator<(
                const struct tree& lhs,
                const struct tree& rhs
            ) noexcept -> bool {
                return lhs.value < rhs.value;
            }
        };

        // ── `class open_heap` Definition ────────────────────────────────────
        // Uses the protected members, as classes derived from
        // `std::priority_queue` can.
        class open_heap : public binary_heap<int> {
        public:
            // ── Constructors ────────────────────────────────────────────────
            using binary_heap<int>::binary_heap;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto container() const -> const container_type& { return this->c; }

            [[nodiscard]]
            auto comparator() const -> const value_compare& {
                return this->comp;
            }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_heap = binary_heap<int>;

        using least_heap = binary_heap<int, vector<int>, std::greater<int>>;

        using either_heap = binary_heap<int, vector<int>, struct either_way>;

        using int_allocator = struct test_allocator<int>;

        using allocated_vector = vector<int, int_allocator>;

        using allocated_heap =
            binary_heap<int, allocated_vector, struct either_way>;

        using adapted_containers = ::testing::Types<
            vector<int>,
            std::vector<int>,
            std::deque<int>
        >;

        // ── Constants ───────────────────────────────────────────────────────
        constexpr struct either_way least_first{true};

        // ── Functions ───────────────────────────────────────────────────────
        // Pops every element, and returns them in the order they came out.
        template<typename Heap>
        [[nodiscard]]
        constexpr auto drain(Heap heap) {
            std::vector<typename Heap::value_type> values;
            while (!heap.empty()) {
                values.push_back(heap.top());
                heap.pop();
            }
            return values;
        }
    } // namespace

    TYPED_TEST_SUITE(container_tests, adapted_containers);

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, default_arguments) {
        static_assert(
            std::is_same_v<
                int_heap,
                binary_heap<int, vector<int>, std::less<int>>
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, come_from_container) {
        using container = std::vector<bool>;
        using heap = binary_heap<bool, container>;

        static_assert(std::is_same_v<heap::value_type, bool>);
        static_assert(
            std::is_same_v<heap::reference, container::reference>
        );
        static_assert(
            std::is_same_v<heap::const_reference, container::const_reference>
        );
        static_assert(
            std::is_same_v<heap::size_type, container::size_type>
        );
        static_assert(std::is_same_v<heap::container_type, container>);
        static_assert(std::is_same_v<heap::value_compare, std::less<bool>>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_heap heap;

        EXPECT_TRUE(heap.empty());
        EXPECT_EQ(heap.size(), 0u);
    }

    TEST_F(constructor_tests, comparator_constructor) {
        either_heap heap(least_first);
        heap.push(2);
        heap.push(1);
        heap.push(3);

        EXPECT_THAT(drain(heap), ElementsAre(1, 2, 3));
        static_assert(!std::is_convertible_v<struct either_way, either_heap>);
    }

    TEST_F(constructor_tests, container_constructor__copies) {
        const vector<int> values{2, 5, 1};

        const either_heap heap(least_first, values);

        EXPECT_THAT(drain(heap), ElementsAre(1, 2, 5));
        EXPECT_THAT(values, ElementsAre(2, 5, 1));
    }

    TEST_F(constructor_tests, container_constructor__moves) {
        vector<int> values{2, 5, 1};
        const int* const buffer = values.data();

        const open_heap heap({}, std::move(values));

        EXPECT_EQ(heap.container().data(), buffer);
        EXPECT_THAT(drain(heap), ElementsAre(5, 2, 1));
    }

    TEST_F(constructor_tests, iterator_constructor) {
        const std::vector<int> values{2, 5, 1};

        const int_heap most(values.begin(), values.end());
        const either_heap least(values.begin(), values.end(), least_first);

        EXPECT_THAT(drain(most), ElementsAre(5, 2, 1));
        EXPECT_THAT(drain(least), ElementsAre(1, 2, 5));
    }

    TEST_F(constructor_tests, iterator_constructor__input) {
        std::istringstream input("4 6 5");

        const int_heap heap{
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        };

        EXPECT_THAT(drain(heap), ElementsAre(6, 5, 4));
    }

    TEST_F(constructor_tests, iterator_constructor__with_container) {
        const std::vector<int> values{2, 5, 1};
        const vector<int> others{3, 0};

        const either_heap copied(
            values.begin(),
            values.end(),
            least_first,
            others
        );
        const either_heap moved(
            values.begin(),
            values.end(),
            least_first,
            vector<int>{4, 6}
        );

        EXPECT_THAT(drain(copied), ElementsAre(0, 1, 2, 3, 5));
        EXPECT_THAT(drain(moved), ElementsAre(1, 2, 4, 5, 6));
        EXPECT_THAT(others, ElementsAre(3, 0));
    }

    TEST_F(constructor_tests, iterator_constructor__not_iterators) {
        static_assert(!std::is_constructible_v<int_heap, int, int>);

        SUCCEED();
    }

    TEST_F(constructor_tests, from_range_constructor) {
        auto evens =
            std::views::iota(0, 6) | std::views::filter([](const int x) {
                return x % 2 == 0;
            });

        const int_heap most(std::from_range, evens);
        const either_heap least(std::from_range, evens, least_first);

        EXPECT_THAT(drain(most), ElementsAre(4, 2, 0));
        EXPECT_THAT(drain(least), ElementsAre(0, 2, 4));
    }

    TEST_F(constructor_tests, allocator_constructors) {
        const int_allocator alloc(7);
        const std::vector<int> values{2, 5, 1};
        const allocated_vector others({3, 0}, int_allocator(1));
        const auto drained = [&](const allocated_heap& heap) {
            return drain(allocated_heap(heap, alloc));
        };

        EXPECT_TRUE(allocated_heap(alloc).empty());
        EXPECT_TRUE(allocated_heap(least_first, alloc).empty());
        EXPECT_THAT(
            drained(allocated_heap(least_first, others, alloc)),
            ElementsAre(0, 3)
        );
        EXPECT_THAT(
            drained(allocated_heap(least_first, allocated_vector(others), alloc)),
            ElementsAre(0, 3)
        );
        EXPECT_THAT(
            drained(allocated_heap(values.begin(), values.end(), alloc)),
            ElementsAre(5, 2, 1)
        );
        EXPECT_THAT(
            drained(
                allocated_heap(
                    values.begin(),
                    values.end(),
                    least_first,
                    alloc
                )
            ),
            ElementsAre(1, 2, 5)
        );
        EXPECT_THAT(
            drained(
                allocated_heap(
                    values.begin(),
                    values.end(),
                    least_first,
                    others,
                    alloc
                )
            ),
            ElementsAre(0, 1, 2, 3, 5)
        );
        EXPECT_THAT(
            drained(
                allocated_heap(
                    values.begin(),
                    values.end(),
                    least_first,
                    allocated_vector(others),
                    alloc
                )
            ),
            ElementsAre(0, 1, 2, 3, 5)
        );
        EXPECT_THAT(
            drained(allocated_heap(std::from_range, values, alloc)),
            ElementsAre(5, 2, 1)
        );
        EXPECT_THAT(
            drained(allocated_heap(std::from_range, values, least_first, alloc)),
            ElementsAre(1, 2, 5)
        );
        EXPECT_EQ(int_allocator::live, 2);
    }

    TEST_F(constructor_tests, allocator_constructors__reach_container) {
        class heap : public allocated_heap {
        public:
            using allocated_heap::allocated_heap;

            [[nodiscard]]
            auto id() const -> int { return this->c.get_allocator().id; }
        };
        const int_allocator alloc(7);
        const std::vector<int> values{2, 5, 1};
        const auto comp = least_first;
        const allocated_vector others({3}, int_allocator(1));

        EXPECT_EQ(heap(alloc).id(), 7);
        EXPECT_EQ(heap(comp, alloc).id(), 7);
        EXPECT_EQ(heap(comp, others, alloc).id(), 7);
        EXPECT_EQ(heap(comp, allocated_vector(others), alloc).id(), 7);
        EXPECT_EQ(heap(values.begin(), values.end(), alloc).id(), 7);
        EXPECT_EQ(heap(values.begin(), values.end(), comp, alloc).id(), 7);
        EXPECT_EQ(heap(std::from_range, values, alloc).id(), 7);
        EXPECT_EQ(heap(std::from_range, values, comp, alloc).id(), 7);
    }

    TEST_F(constructor_tests, allocator_constructors__need_support) {
        static_assert(!std::is_constructible_v<int_heap, int_allocator>);
        static_assert(
            !std::is_constructible_v<int_heap, const int_heap&, int_allocator>
        );
        static_assert(!std::uses_allocator_v<int_heap, int_allocator>);
        static_assert(std::uses_allocator_v<int_heap, std::allocator<int>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor) {
        int_heap source(std::from_range, std::vector{2, 5, 1});

        const int_heap copy = source;
        source.pop();

        EXPECT_THAT(drain(copy), ElementsAre(5, 2, 1));
        EXPECT_THAT(drain(source), ElementsAre(2, 1));
    }

    TEST_F(constructor_tests, move_constructor__leaves_empty) {
        int_heap source(std::from_range, std::vector{2, 5, 1});

        const int_heap moved = std::move(source);

        EXPECT_THAT(drain(moved), ElementsAre(5, 2, 1));
        EXPECT_TRUE(source.empty());
        static_assert(std::is_nothrow_move_constructible_v<int_heap>);
    }

    TEST_F(constructor_tests, move_constructor__unequal_allocator) {
        // The container can't hand over its buffer, so it would leave its
        // elements behind.
        allocated_heap source(
            std::from_range,
            std::vector{2, 5, 1},
            int_allocator(1)
        );

        const allocated_heap moved(std::move(source), int_allocator(2));

        EXPECT_THAT(drain(moved), ElementsAre(5, 2, 1));
        EXPECT_TRUE(source.empty());
    }

    // ── Deduction Guide Tests ───────────────────────────────────────────────
    TEST_F(deduction_guide_tests, containers) {
        using greater = std::greater<int>;
        const int_allocator alloc(1);
        const allocated_vector allocated({1}, alloc);

        const binary_heap from_container(greater(), std::deque<int>{1});
        const binary_heap with_allocator(greater(), allocated, alloc);

        static_assert(
            std::is_same_v<
                decltype(from_container),
                const binary_heap<int, std::deque<int>, greater>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(with_allocator),
                const binary_heap<int, allocated_vector, greater>
            >
        );
    }

    TEST_F(deduction_guide_tests, iterators) {
        using greater = std::greater<int>;
        const std::deque<int> values{1, 2};
        const auto first = values.begin();
        const auto last = values.end();
        const int_allocator alloc(1);
        const allocated_vector allocated({1}, alloc);

        const binary_heap plain(first, last);
        const binary_heap compared(first, last, greater());
        const binary_heap contained(first, last, greater(), values);
        const binary_heap with_alloc(first, last, alloc);
        const binary_heap compared_alloc(first, last, greater(), alloc);
        const binary_heap all(first, last, greater(), allocated, alloc);

        static_assert(std::is_same_v<decltype(plain), const int_heap>);
        static_assert(std::is_same_v<decltype(compared), const least_heap>);
        static_assert(
            std::is_same_v<
                decltype(contained),
                const binary_heap<int, std::deque<int>, greater>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(with_alloc),
                const binary_heap<int, allocated_vector>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(compared_alloc),
                const binary_heap<int, allocated_vector, greater>
            >
        );
        static_assert(
            std::is_same_v<decltype(all), decltype(compared_alloc)>
        );
    }

    TEST_F(deduction_guide_tests, ranges) {
        using greater = std::greater<int>;
        const std::vector<int> values{1, 2};
        const int_allocator alloc(1);

        const binary_heap plain(std::from_range, values);
        const binary_heap compared(std::from_range, values, greater());
        const binary_heap with_alloc(std::from_range, values, alloc);
        const binary_heap all(std::from_range, values, greater(), alloc);

        static_assert(std::is_same_v<decltype(plain), const int_heap>);
        static_assert(std::is_same_v<decltype(compared), const least_heap>);
        static_assert(
            std::is_same_v<
                decltype(with_alloc),
                const binary_heap<int, allocated_vector>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(all),
                const binary_heap<int, allocated_vector, greater>
            >
        );
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        throwing::countdown = -1;
        const int live = throwing::live;
        {
            binary_heap<struct throwing> heap;
            for (int i = 0; i < 50; ++i) {
                heap.emplace(i);
            }
            heap.pop();

            EXPECT_EQ(throwing::live, live + 49);
        }

        EXPECT_EQ(throwing::live, live);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__copies_comparator) {
        const either_heap source(least_first, vector<int>{2, 5, 1});
        either_heap heap;
        heap.push(9);

        heap = source;

        EXPECT_THAT(drain(heap), ElementsAre(1, 2, 5));
        EXPECT_THAT(drain(source), ElementsAre(1, 2, 5));
    }

    TEST_F(operator_tests, move_assignment__leaves_empty) {
        either_heap source(least_first, vector<int>{2, 5, 1});
        either_heap heap;
        heap.push(9);

        heap = std::move(source);

        EXPECT_THAT(drain(heap), ElementsAre(1, 2, 5));
        EXPECT_TRUE(source.empty());
        static_assert(std::is_nothrow_move_assignable_v<either_heap>);
    }

    TEST_F(operator_tests, move_assignment__self) {
        int_heap heap(std::from_range, std::vector{2, 5, 1});
        int_heap& self = heap;

        heap = std::move(self);

        EXPECT_THAT(drain(heap), ElementsAre(5, 2, 1));
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, top__is_const) {
        int_heap heap;
        heap.push(1);

        static_assert(std::is_same_v<decltype(heap.top()), const int&>);

        EXPECT_EQ(heap.top(), 1);
    }

    TEST_F(method_tests, push__copies_and_moves) {
        binary_heap<std::string> heap;
        const std::string copied = "a string too long to be stored inline";
        std::string moved = "the other string, which is also a long one";
        const char* const buffer = moved.data();

        heap.push(copied);
        heap.push(std::move(moved));

        EXPECT_EQ(heap.top().data(), buffer);
        heap.pop();
        EXPECT_EQ(heap.top(), copied);
    }

    TEST_F(method_tests, push__own_element_while_growing) {
        binary_heap<std::string> heap;
        heap.push("a string too long to be stored inline");

        for (int i = 0; i < 20; ++i) {
            heap.push(heap.top());
        }

        EXPECT_EQ(heap.size(), 21u);
        for (const std::string& value : drain(heap)) {
            EXPECT_EQ(value, "a string too long to be stored inline");
        }
    }

    TEST_F(method_tests, emplace__constructs_in_place) {
        binary_heap<std::string> heap;

        heap.emplace(3u, 'a');
        heap.emplace("b");

        static_assert(std::is_void_v<decltype(heap.emplace("c"))>);
        EXPECT_THAT(drain(heap), ElementsAre("b", "aaa"));
    }

    TEST_F(method_tests, push_range) {
        int_heap heap(std::from_range, std::vector{2, 5, 1});

        heap.push_range(std::vector{4, 9, 0});
        heap.push_range(std::vector<int>());

        EXPECT_THAT(drain(heap), ElementsAre(9, 5, 4, 2, 1, 0));
    }

    TEST_F(method_tests, push_range__single_pass) {
        std::istringstream input("4 9 0");
        int_heap heap;

        heap.push_range(std::views::istream<int>(input));

        EXPECT_THAT(drain(heap), ElementsAre(9, 4, 0));
    }

    TEST_F(method_tests, pop__down_to_empty) {
        int_heap heap;
        heap.push(1);
        heap.push(2);

        heap.pop();
        EXPECT_EQ(heap.top(), 1);
        heap.pop();
        EXPECT_TRUE(heap.empty());

        heap.push(3);
        EXPECT_EQ(heap.top(), 3);
    }

    TEST_F(method_tests, move_only_elements) {
        binary_heap<
            std::unique_ptr<int>,
            vector<std::unique_ptr<int>>,
            struct pointee_less
        > heap;
        for (const int x : {3, 1, 4, 1, 5, 9, 2, 6}) {
            heap.push(std::make_unique<int>(x));
        }

        for (const int x : {9, 6, 5, 4, 3, 2, 1, 1}) {
            ASSERT_NE(heap.top(), nullptr);
            EXPECT_EQ(*heap.top(), x);
            heap.pop();
        }
    }

    TEST_F(method_tests, swap__exchanges_comparators) {
        either_heap lhs(least_first, vector<int>{1, 2});
        either_heap rhs(either_way{}, vector<int>{3, 4});

        lhs.swap(rhs);
        lhs.push(5);
        rhs.push(0);

        EXPECT_THAT(drain(lhs), ElementsAre(5, 4, 3));
        EXPECT_THAT(drain(rhs), ElementsAre(0, 1, 2));
        static_assert(noexcept(lhs.swap(rhs)));
    }

    TEST_F(method_tests, protected_members) {
        const open_heap heap(std::from_range, std::vector{2, 5, 1});

        EXPECT_TRUE(
            std::ranges::is_heap(heap.container(), heap.comparator())
        );
    }

    // ── Container Tests ─────────────────────────────────────────────────────
    TYPED_TEST(container_tests, matches_priority_queue) {
        std::mt19937 random(1);
        binary_heap<int, TypeParam> heap;
        std::priority_queue<int> model;

        for (int step = 0; step < 20000; ++step) {
            // Grows for a while, then shrinks, over and over.
            const bool growing = step / 1000 % 2 == 0;
            const auto choice = random() % 10;
            const int value = static_cast<int>(random() % 500);
            if (step % 997 == 0) {
                const std::vector<int> values(5, value);
                heap.push_range(values);
                for (const int x : values) {
                    model.push(x);
                }
            } else if (model.empty() || (choice < 7) == growing) {
                heap.push(value);
                model.push(value);
            } else {
                heap.pop();
                model.pop();
            }

            ASSERT_EQ(heap.size(), model.size());
            ASSERT_EQ(heap.empty(), model.empty());
            if (!model.empty()) {
                ASSERT_EQ(heap.top(), model.top());
            }
        }
    }

    TYPED_TEST(container_tests, every_size_drains_in_order) {
        std::mt19937 random(2);
        for (int n = 0; n <= 70; ++n) {
            std::vector<int> values(static_cast<std::size_t>(n));
            std::iota(values.begin(), values.end(), 0);
            std::ranges::shuffle(values, random);

            const binary_heap<int, TypeParam> heap(std::from_range, values);

            std::ranges::sort(values, std::greater());
            EXPECT_EQ(drain(heap), values);
        }
    }

    TEST_F(method_tests, elements_behind_proxies) {
        binary_heap<bool, std::vector<bool>> heap;
        heap.push(false);
        heap.push(true);
        heap.push_range(std::vector{false, true});

        EXPECT_THAT(drain(heap), ElementsAre(true, true, false, false));
    }

    // ── Complexity Tests ────────────────────────────────────────────────────
    // The most comparisons that `std::push_heap`, `std::pop_heap` and
    // `std::make_heap` may use.
    TEST_F(complexity_tests, comparisons) {
        int calls = 0;
        using heap = binary_heap<int, vector<int>, struct counted_less>;
        std::mt19937 random(3);
        std::vector<int> values(5000);
        std::iota(values.begin(), values.end(), 0);

        // Rising values are the worst case for pushing.
        heap rising(counted_less{&calls});
        for (const int x : values) {
            calls = 0;
            rising.push(x);
            EXPECT_LE(calls, std::bit_width(rising.size()));
        }
        while (!rising.empty()) {
            const int most = 2 * std::bit_width(rising.size());
            calls = 0;
            rising.pop();
            EXPECT_LE(calls, most);
        }

        std::ranges::shuffle(values, random);
        calls = 0;
        heap built(values.begin(), values.end(), counted_less{&calls});
        EXPECT_LE(calls, 3 * 5000);

        // `value` goes nearly to the bottom, so popping takes about one
        // comparison for each level.
        calls = 0;
        while (!built.empty()) {
            built.pop();
        }
        EXPECT_LE(calls, 5000 * 14);
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, push__copy_throws) {
        throwing::countdown = -1;
        const int live = throwing::live;
        {
            binary_heap<struct throwing> heap;
            for (const int x : {2, 5, 1}) {
                heap.emplace(x);
            }
            const struct throwing value(9);

            throwing::countdown = 1;
            EXPECT_THROW(heap.push(value), std::runtime_error);
            throwing::countdown = -1;

            // Nothing was added, so the heap is as it was.
            EXPECT_EQ(heap.size(), 3u);
            EXPECT_EQ(heap.top().value, 5);
        }
        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, constructor__copy_throws) {
        throwing::countdown = -1;
        const std::vector<struct throwing> values{2, 5, 1};
        const int live = throwing::live;

        throwing::countdown = 3;
        EXPECT_THROW(
            binary_heap<struct throwing>(values.begin(), values.end()),
            std::runtime_error
        );
        throwing::countdown = -1;

        EXPECT_EQ(throwing::live, live);
    }

    TEST_F(exception_tests, comparator_throws__keeps_every_object) {
        throwing::countdown = -1;
        const int live = throwing::live;
        {
            bool fails = false;
            const auto comp = [&](
                const struct throwing& lhs,
                const struct throwing& rhs
            ) {
                if (fails) {
                    throw std::runtime_error("comp");
                }
                return lhs < rhs;
            };
            binary_heap<
                struct throwing,
                vector<struct throwing>,
                decltype(comp)
            > heap(comp);
            for (const int x : {2, 5, 1}) {
                heap.emplace(x);
            }

            fails = true;
            EXPECT_THROW(heap.emplace(3), std::runtime_error);
            EXPECT_THROW(heap.pop(), std::runtime_error);

            EXPECT_EQ(heap.size(), 4u);
            EXPECT_EQ(throwing::live, live + 4);
        }
        EXPECT_EQ(throwing::live, live);
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, every_operation_at_compile_time) {
        static_assert([] {
            int_heap heap(std::from_range, std::vector{3, 1, 4});
            heap.push(1);
            heap.emplace(5);
            heap.push_range(std::vector{9, 2, 6});
            int_heap copy = heap;
            int_heap other;
            swap(copy, other);
            copy = std::move(other);
            copy.pop();
            return drain(heap) == std::vector{9, 6, 5, 4, 3, 2, 1, 1} &&
                copy.top() == 6 && copy.size() == 7 && other.empty();
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, elements_that_own_memory) {
        static_assert([] {
            binary_heap<vector<int>> heap;
            heap.push({1, 2});
            heap.push({3});
            heap.push(heap.top());
            heap.pop();
            heap.pop();
            return heap.top() == vector<int>{1, 2};
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, swap__free_function) {
        int_heap lhs(std::from_range, std::vector{1, 2});
        int_heap rhs(std::from_range, std::vector{3});

        using std::swap;
        swap(lhs, rhs);

        EXPECT_THAT(drain(lhs), ElementsAre(3));
        EXPECT_THAT(drain(rhs), ElementsAre(2, 1));
        static_assert(std::is_nothrow_swappable_v<int_heap>);
    }

    TEST_F(function_tests, incomplete_element_type) {
        struct tree root;
        root.children.push(tree{1, {}});
        root.children.push(tree{2, {}});

        EXPECT_EQ(root.children.top().value, 2);
    }

    TEST_F(function_tests, empty_comparator_takes_no_space) {
        EXPECT_EQ(sizeof(int_heap), sizeof(vector<int>));
    }

#ifdef __cpp_lib_format_ranges
    TEST_F(function_tests, format__as_range) {
        const int_heap heap(std::from_range, std::vector{1, 3});
        binary_heap<std::string> strings;
        strings.push("a");

        EXPECT_EQ(std::format("{}", heap), "[3, 1]");
        EXPECT_EQ(std::format("{:n:02}", heap), "03, 01");
        EXPECT_EQ(std::format(L"{}", heap), L"[3, 1]");
        EXPECT_EQ(std::format("{}", strings), "[\"a\"]");
        static_assert(
            !std::formattable<
                binary_heap<struct throwing>,
                char
            >
        );
    }
#endif // #ifdef __cpp_lib_format_ranges
} // namespace containers::binary_heap_testing
