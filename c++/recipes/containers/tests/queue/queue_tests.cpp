// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <compare>
#include <concepts>
#include <deque>
#include <format>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <queue>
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
#include <containers/queue.hpp>

namespace containers::queue_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::deque;
    using containers::queue;
    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class deduction_guide_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // Runs with each kind of container that a queue may adapt.
        template<typename Container>
        class container_tests : public ::testing::Test {};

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
                return std::allocator<T>().allocate(n);
            }

            void deallocate(T* const ptr, const std::size_t n) noexcept {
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

            // ── Destructor ──────────────────────────────────────────────────
            ~throwing() { --live; }

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const struct throwing&
            ) -> struct throwing& = default;
        };

        // ── `class minimal_container` Definition ────────────────────────────
        // Has only what a queue needs: no `append_range`, no allocator, and an
        // `emplace_back` that returns nothing. It can be compared with `==`
        // and `<`, but not with `<=>`.
        class minimal_container {
        private:
            // ── Fields ──────────────────────────────────────────────────────
            std::list<int> values;

        public:
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = int;

            using reference = int&;

            using const_reference = const int&;

            using size_type = std::size_t;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend auto operator==(
                const minimal_container& lhs,
                const minimal_container& rhs
            ) -> bool = default;

            [[nodiscard]]
            friend auto operator<(
                const minimal_container& lhs,
                const minimal_container& rhs
            ) -> bool {
                return lhs.values < rhs.values;
            }

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto empty() const -> bool { return this->values.empty(); }

            [[nodiscard]]
            auto size() const -> size_type { return this->values.size(); }

            [[nodiscard]]
            auto front() -> int& { return this->values.front(); }

            [[nodiscard]]
            auto front() const -> const int& { return this->values.front(); }

            [[nodiscard]]
            auto back() -> int& { return this->values.back(); }

            [[nodiscard]]
            auto back() const -> const int& { return this->values.back(); }

            void push_back(const int value) { this->values.push_back(value); }

            void emplace_back(const int value) {
                this->values.push_back(value);
            }

            void pop_front() { this->values.pop_front(); }
        };

        // ── `struct unordered` Definition ───────────────────────────────────
        // Can't be compared at all.
        struct unordered {};

        // ── `class open_queue` Definition ───────────────────────────────────
        // Uses the protected member, as classes derived from `std::queue` can.
        template<typename T, typename Container = deque<T>>
        class open_queue : public queue<T, Container> {
        public:
            // ── Constructors ────────────────────────────────────────────────
            using queue<T, Container>::queue;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto container() const -> const Container& { return this->c; }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_queue = queue<int>;

        using int_allocator = struct test_allocator<int>;

        using allocated_deque = deque<int, int_allocator>;

        using allocated_queue = queue<int, allocated_deque>;

        using adapted_containers = ::testing::Types<
            deque<int>,
            std::deque<int>,
            std::list<int>,
            minimal_container
        >;

        // ── Functions ───────────────────────────────────────────────────────
        // Pops every element, and returns them in the order they came out.
        template<typename Queue>
        [[nodiscard]]
        constexpr auto drain(Queue values) {
            std::vector<typename Queue::value_type> drained;
            while (!values.empty()) {
                drained.push_back(values.front());
                values.pop();
            }
            return drained;
        }
    } // namespace

    TYPED_TEST_SUITE(container_tests, adapted_containers);

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, default_container) {
        static_assert(std::is_same_v<int_queue, queue<int, deque<int>>>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, come_from_container) {
        using container = std::list<int>;
        using adaptor = queue<int, container>;

        static_assert(std::is_same_v<adaptor::value_type, int>);
        static_assert(
            std::is_same_v<adaptor::reference, container::reference>
        );
        static_assert(
            std::is_same_v<
                adaptor::const_reference,
                container::const_reference
            >
        );
        static_assert(
            std::is_same_v<adaptor::size_type, container::size_type>
        );
        static_assert(std::is_same_v<adaptor::container_type, container>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_queue values;

        EXPECT_TRUE(values.empty());
        EXPECT_EQ(values.size(), 0u);
    }

    TEST_F(constructor_tests, container_constructor__copies) {
        const deque<int> container{2, 5, 1};

        const int_queue values(container);

        EXPECT_THAT(drain(values), ElementsAre(2, 5, 1));
        EXPECT_THAT(container, ElementsAre(2, 5, 1));
        static_assert(!std::is_convertible_v<const deque<int>&, int_queue>);
    }

    TEST_F(constructor_tests, container_constructor__moves) {
        deque<int> container{2, 5, 1};
        const int* const first = &container.front();

        const int_queue values(std::move(container));

        EXPECT_EQ(&values.front(), first);
        EXPECT_THAT(drain(values), ElementsAre(2, 5, 1));
        static_assert(!std::is_convertible_v<deque<int>, int_queue>);
    }

    TEST_F(constructor_tests, iterator_constructor) {
        const std::vector<int> source{2, 5, 1};

        const int_queue values(source.begin(), source.end());

        EXPECT_THAT(drain(values), ElementsAre(2, 5, 1));
        static_assert(!std::is_constructible_v<int_queue, int, int>);
    }

    TEST_F(constructor_tests, iterator_constructor__input) {
        std::istringstream input("4 6 5");

        const int_queue values{
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        };

        EXPECT_THAT(drain(values), ElementsAre(4, 6, 5));
    }

    TEST_F(constructor_tests, from_range_constructor) {
        auto evens =
            std::views::iota(0, 6) | std::views::filter([](const int x) {
                return x % 2 == 0;
            });

        const int_queue values(std::from_range, evens);
        const queue<int, std::list<int>> adapted(std::from_range, evens);

        EXPECT_THAT(drain(values), ElementsAre(0, 2, 4));
        EXPECT_THAT(drain(adapted), ElementsAre(0, 2, 4));
        static_assert(
            !std::is_constructible_v<
                int_queue,
                std::from_range_t,
                std::vector<std::string>
            >
        );
    }

    TEST_F(constructor_tests, allocator_constructors) {
        using adaptor = open_queue<int, allocated_deque>;
        const int_allocator alloc(7);
        const std::vector<int> source{2, 5, 1};
        const allocated_deque container({3, 0}, int_allocator(1));

        const adaptor empty(alloc);
        const adaptor copied(container, alloc);
        const adaptor moved(allocated_deque(container), alloc);
        const adaptor from_iterators(source.begin(), source.end(), alloc);
        const adaptor from_range(std::from_range, source, alloc);

        EXPECT_TRUE(empty.empty());
        EXPECT_THAT(copied.container(), ElementsAre(3, 0));
        EXPECT_THAT(moved.container(), ElementsAre(3, 0));
        EXPECT_THAT(from_iterators.container(), ElementsAre(2, 5, 1));
        EXPECT_THAT(from_range.container(), ElementsAre(2, 5, 1));
        for (
            const adaptor* const values :
            {&empty, &copied, &moved, &from_iterators, &from_range}
        ) {
            EXPECT_EQ(values->container().get_allocator().id, 7);
        }
        static_assert(!std::is_convertible_v<int_allocator, allocated_queue>);
    }

    TEST_F(constructor_tests, allocator_constructors__need_support) {
        static_assert(!std::is_constructible_v<int_queue, int_allocator>);
        static_assert(
            !std::is_constructible_v<
                int_queue,
                const int_queue&,
                int_allocator
            >
        );
        static_assert(!std::uses_allocator_v<int_queue, int_allocator>);
        static_assert(std::uses_allocator_v<int_queue, std::allocator<int>>);
        static_assert(
            !std::uses_allocator_v<
                queue<int, minimal_container>,
                std::allocator<int>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor) {
        int_queue source(std::from_range, std::vector{2, 5, 1});

        const int_queue copy = source;
        source.pop();

        EXPECT_THAT(drain(copy), ElementsAre(2, 5, 1));
        EXPECT_THAT(drain(source), ElementsAre(5, 1));
    }

    TEST_F(constructor_tests, copy_constructor__with_allocator) {
        using adaptor = open_queue<int, allocated_deque>;
        const allocated_queue source(
            std::from_range,
            std::vector{2, 5, 1},
            int_allocator(1)
        );

        const adaptor copy(source, int_allocator(2));

        EXPECT_THAT(copy.container(), ElementsAre(2, 5, 1));
        EXPECT_EQ(copy.container().get_allocator().id, 2);
        EXPECT_EQ(source.size(), 3u);
    }

    TEST_F(constructor_tests, move_constructor) {
        int_queue source(std::from_range, std::vector{2, 5, 1});
        const int* const first = &source.front();

        const int_queue moved = std::move(source);

        EXPECT_EQ(&moved.front(), first);
        EXPECT_THAT(drain(moved), ElementsAre(2, 5, 1));
        EXPECT_TRUE(source.empty());
        static_assert(std::is_nothrow_move_constructible_v<int_queue>);
    }

    TEST_F(constructor_tests, move_constructor__with_allocator) {
        using adaptor = open_queue<int, allocated_deque>;
        allocated_queue source(
            std::from_range,
            std::vector{2, 5, 1},
            int_allocator(1)
        );

        const adaptor moved(std::move(source), int_allocator(2));

        EXPECT_THAT(moved.container(), ElementsAre(2, 5, 1));
        EXPECT_EQ(moved.container().get_allocator().id, 2);
    }

    // ── Deduction Guide Tests ───────────────────────────────────────────────
    TEST_F(deduction_guide_tests, containers) {
        const int_allocator alloc(1);
        const allocated_deque allocated({1}, alloc);

        const queue from_container(std::list<int>{1});
        const queue with_allocator(allocated, alloc);
        const queue copy(from_container);

        static_assert(
            std::is_same_v<
                decltype(from_container),
                const queue<int, std::list<int>>
            >
        );
        static_assert(
            std::is_same_v<decltype(with_allocator), const allocated_queue>
        );
        static_assert(
            std::is_same_v<decltype(copy), decltype(from_container)>
        );
    }

    TEST_F(deduction_guide_tests, iterators) {
        const std::vector<int> source{1, 2};

        const queue plain(source.begin(), source.end());
        const queue with_allocator(
            source.begin(),
            source.end(),
            int_allocator(1)
        );

        static_assert(std::is_same_v<decltype(plain), const int_queue>);
        static_assert(
            std::is_same_v<decltype(with_allocator), const allocated_queue>
        );
    }

    TEST_F(deduction_guide_tests, ranges) {
        const std::vector<int> source{1, 2};

        const queue plain(std::from_range, source);
        const queue with_allocator(std::from_range, source, int_allocator(1));

        static_assert(std::is_same_v<decltype(plain), const int_queue>);
        static_assert(
            std::is_same_v<decltype(with_allocator), const allocated_queue>
        );
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_elements) {
        throwing::countdown = -1;
        const int live = throwing::live;
        {
            queue<struct throwing> values;
            for (int i = 0; i < 50; ++i) {
                values.emplace(i);
            }
            values.pop();

            EXPECT_EQ(throwing::live, live + 49);
        }

        EXPECT_EQ(throwing::live, live);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment) {
        const int_queue source(std::from_range, std::vector{2, 5, 1});
        int_queue values;
        values.push(9);

        values = source;

        EXPECT_THAT(drain(values), ElementsAre(2, 5, 1));
        EXPECT_THAT(drain(source), ElementsAre(2, 5, 1));
    }

    TEST_F(operator_tests, move_assignment) {
        int_queue source(std::from_range, std::vector{2, 5, 1});
        int_queue values;
        values.push(9);

        values = std::move(source);

        EXPECT_THAT(drain(values), ElementsAre(2, 5, 1));
        static_assert(std::is_nothrow_move_assignable_v<int_queue>);
    }

    TYPED_TEST(container_tests, comparison_operators) {
        const auto make = [](const std::vector<int>& source) {
            queue<int, TypeParam> values;
            values.push_range(source);
            return values;
        };
        const std::vector<std::vector<int>> sources{
            {},
            {1},
            {1, 2},
            {1, 3},
            {2},
        };

        for (const std::vector<int>& lhs : sources) {
            for (const std::vector<int>& rhs : sources) {
                EXPECT_EQ(make(lhs) == make(rhs), lhs == rhs);
                EXPECT_EQ(make(lhs) != make(rhs), lhs != rhs);
                if constexpr (std::three_way_comparable<TypeParam>) {
                    EXPECT_EQ(make(lhs) < make(rhs), lhs < rhs);
                    EXPECT_EQ(make(lhs) > make(rhs), lhs > rhs);
                    EXPECT_EQ(make(lhs) <= make(rhs), lhs <= rhs);
                    EXPECT_EQ(make(lhs) >= make(rhs), lhs >= rhs);
                    EXPECT_EQ(make(lhs) <=> make(rhs), lhs <=> rhs);
                }
            }
        }
    }

    TEST_F(operator_tests, comparisons__are_the_containers) {
        using minimal = queue<int, minimal_container>;
        minimal lhs;
        minimal rhs;
        rhs.push(1);

        // The container has `<`, but none of the other ordering operators.
        EXPECT_TRUE(lhs < rhs);
        EXPECT_FALSE(rhs < lhs);
        static_assert(!std::three_way_comparable<minimal>);
        static_assert(!std::totally_ordered<minimal>);

        // Elements that can't be compared are still fine in a queue.
        static_assert(!std::equality_comparable<queue<struct unordered>>);
        static_assert(!std::three_way_comparable<queue<struct unordered>>);
    }

    TEST_F(operator_tests, three_way_comparison__category) {
        const queue<double> number(std::from_range, std::vector{1.0});
        const queue<double> nan(
            std::from_range,
            std::vector{std::numeric_limits<double>::quiet_NaN()}
        );

        EXPECT_EQ(number <=> nan, std::partial_ordering::unordered);
        EXPECT_FALSE(nan == nan);
        EXPECT_TRUE(nan != nan);
        EXPECT_FALSE(number < nan);
        EXPECT_FALSE(number >= nan);
        static_assert(
            std::is_same_v<
                std::compare_three_way_result_t<int_queue>,
                std::strong_ordering
            >
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, front_and_back) {
        int_queue values(std::from_range, std::vector{2, 5, 1});
        const int_queue& view = values;

        values.front() = 7;
        values.back() = 8;

        EXPECT_EQ(view.front(), 7);
        EXPECT_EQ(view.back(), 8);
        static_assert(std::is_same_v<decltype(values.front()), int&>);
        static_assert(std::is_same_v<decltype(values.back()), int&>);
        static_assert(std::is_same_v<decltype(view.front()), const int&>);
        static_assert(std::is_same_v<decltype(view.back()), const int&>);
    }

    TEST_F(method_tests, push__copies_and_moves) {
        queue<std::string> values;
        const std::string copied = "a string too long to be stored inline";
        std::string moved = "the other string, which is also a long one";
        const char* const buffer = moved.data();

        values.push(copied);
        values.push(std::move(moved));

        EXPECT_EQ(values.front(), copied);
        EXPECT_EQ(values.back().data(), buffer);
    }

    TEST_F(method_tests, push__own_element_while_growing) {
        queue<std::string> values;
        values.push("a string too long to be stored inline");

        for (int i = 0; i < 100; ++i) {
            values.push(values.front());
        }

        EXPECT_EQ(values.size(), 101u);
        for (const std::string& value : drain(values)) {
            EXPECT_EQ(value, "a string too long to be stored inline");
        }
    }

    TEST_F(method_tests, emplace__returns_what_container_does) {
        queue<std::string> values;
        queue<int, minimal_container> minimal;

        std::string& added = values.emplace(3u, 'a');
        minimal.emplace(4);

        EXPECT_EQ(&added, &values.back());
        EXPECT_EQ(added, "aaa");
        EXPECT_EQ(minimal.back(), 4);
        static_assert(
            std::is_same_v<decltype(values.emplace("b")), std::string&>
        );
        static_assert(std::is_void_v<decltype(minimal.emplace(4))>);
    }

    TEST_F(method_tests, push_range__single_pass) {
        std::istringstream input("4 9 0");
        int_queue values;
        values.push(1);

        values.push_range(std::views::istream<int>(input));

        EXPECT_THAT(drain(values), ElementsAre(1, 4, 9, 0));
    }

    TEST_F(method_tests, move_only_elements) {
        queue<std::unique_ptr<int>> values;
        values.push(std::make_unique<int>(1));
        values.emplace(std::make_unique<int>(2));

        const std::unique_ptr<int> first = std::move(values.front());
        values.pop();

        EXPECT_EQ(*first, 1);
        EXPECT_EQ(*values.front(), 2);
    }

    TEST_F(method_tests, swap__exchanges_elements) {
        int_queue lhs(std::from_range, std::vector{1, 2});
        int_queue rhs(std::from_range, std::vector{3});

        lhs.swap(rhs);

        EXPECT_THAT(drain(lhs), ElementsAre(3));
        EXPECT_THAT(drain(rhs), ElementsAre(1, 2));
        static_assert(noexcept(lhs.swap(rhs)));
    }

    TEST_F(method_tests, protected_member) {
        const open_queue<int> values(std::from_range, std::vector{2, 5, 1});

        EXPECT_THAT(values.container(), ElementsAre(2, 5, 1));
    }

    // ── Container Tests ─────────────────────────────────────────────────────
    TYPED_TEST(container_tests, matches_std_queue) {
        std::mt19937 random(1);
        queue<int, TypeParam> values;
        std::queue<int> model;

        for (int step = 0; step < 20000; ++step) {
            // Grows for a while, then shrinks, over and over.
            const bool growing = step / 1000 % 2 == 0;
            const auto choice = random() % 10;
            const int value = static_cast<int>(random() % 500);
            if (step % 97 == 0) {
                const std::vector<int> added{value, value + 1, value + 2};
                values.push_range(added);
                for (const int x : added) {
                    model.push(x);
                }
            } else if (model.empty() || (choice < 7) == growing) {
                values.push(value);
                model.push(value);
            } else {
                values.pop();
                model.pop();
            }

            ASSERT_EQ(values.size(), model.size());
            ASSERT_EQ(values.empty(), model.empty());
            if (!model.empty()) {
                ASSERT_EQ(values.front(), model.front());
                ASSERT_EQ(values.back(), model.back());
            }
        }
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, push__copy_throws) {
        throwing::countdown = -1;
        const int live = throwing::live;
        {
            queue<struct throwing> values;
            values.emplace(2);
            values.emplace(5);
            const struct throwing value(9);

            throwing::countdown = 1;
            EXPECT_THROW(values.push(value), std::runtime_error);
            throwing::countdown = -1;

            // Nothing was added, so the queue is as it was.
            EXPECT_EQ(values.size(), 2u);
            EXPECT_EQ(values.front().value, 2);
            EXPECT_EQ(values.back().value, 5);
        }
        EXPECT_EQ(throwing::live, live);
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, every_operation_at_compile_time) {
        static_assert([] {
            int_queue values(std::from_range, std::vector{3, 1, 4});
            values.push(1);
            values.emplace(5);
            values.push_range(std::vector{9, 2, 6});
            int_queue copy = values;
            int_queue other;
            swap(copy, other);
            copy = std::move(other);
            copy.pop();
            return drain(values) == std::vector{3, 1, 4, 1, 5, 9, 2, 6} &&
                copy.front() == 1 && copy.back() == 6 && copy.size() == 7 &&
                copy != values && copy < values && other.empty();
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, swap__free_function) {
        int_queue lhs(std::from_range, std::vector{1, 2});
        int_queue rhs(std::from_range, std::vector{3});

        using std::swap;
        swap(lhs, rhs);

        EXPECT_THAT(drain(lhs), ElementsAre(3));
        EXPECT_THAT(drain(rhs), ElementsAre(1, 2));
        static_assert(std::is_nothrow_swappable_v<int_queue>);
    }

    TEST_F(function_tests, takes_no_more_space_than_container) {
        EXPECT_EQ(sizeof(int_queue), sizeof(deque<int>));
    }

#ifdef __cpp_lib_format_ranges
    TEST_F(function_tests, format__as_range) {
        const int_queue values(std::from_range, std::vector{3, 1});
        queue<std::string> strings;
        strings.push("a");

        EXPECT_EQ(std::format("{}", values), "[3, 1]");
        EXPECT_EQ(std::format("{:n:02}", values), "03, 01");
        EXPECT_EQ(std::format(L"{}", values), L"[3, 1]");
        EXPECT_EQ(std::format("{}", strings), "[\"a\"]");
        static_assert(!std::formattable<queue<struct unordered>, char>);
    }
#endif // #ifdef __cpp_lib_format_ranges
} // namespace containers::queue_testing
