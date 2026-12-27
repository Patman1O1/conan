// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <deque>
#include <format>
#include <iterator>
#include <limits>
#include <list>
#include <memory>
#include <memory_resource>
#include <random>
#include <ranges>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <containers/stack.hpp>

namespace containers::stack_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::deque;
    using containers::stack;
    using ::testing::ElementsAre;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class deduction_guide_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // Runs with each kind of container that a stack may adapt.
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
        // Throws when copied. `live` counts objects not yet destroyed.
        struct throwing {
            // ── Fields ──────────────────────────────────────────────────────
            static inline int live = 0;

            int value;

            // ── Constructors ────────────────────────────────────────────────
            throwing(const int value) : value(value) { ++live; }

            throwing(const struct throwing&) : value(0) {
                throw std::runtime_error("throwing");
            }

            // ── Destructor ──────────────────────────────────────────────────
            ~throwing() { --live; }
        };

        // ── `struct tree` Definition ────────────────────────────────────────
        // Holds a stack of itself while still incomplete.
        struct tree {
            // ── Fields ──────────────────────────────────────────────────────
            int value = 0;

            stack<struct tree> children;
        };

        // ── `struct odd_container` Definition ───────────────────────────────
        // Each comparison gives an answer that no other one would, so tests
        // can see which of them a stack used. It has no `append_range`, and
        // its `emplace_back` returns nothing.
        struct odd_container {
            // ── Type Aliases ────────────────────────────────────────────────
            using value_type = int;

            using reference = int&;

            using const_reference = const int&;

            using size_type = unsigned char;

            // ── Fields ──────────────────────────────────────────────────────
            std::vector<int> values;

            // The one operator that returns true.
            char truth = ' ';

            // ── Operators ───────────────────────────────────────────────────
            auto operator==(const struct odd_container&) const -> bool {
                return this->truth == '=';
            }

            auto operator!=(const struct odd_container&) const -> bool {
                return this->truth == '!';
            }

            auto operator<(const struct odd_container&) const -> bool {
                return this->truth == '<';
            }

            auto operator>(const struct odd_container&) const -> bool {
                return this->truth == '>';
            }

            auto operator<=(const struct odd_container&) const -> bool {
                return this->truth == 'l';
            }

            auto operator>=(const struct odd_container&) const -> bool {
                return this->truth == 'g';
            }

            // ── Methods ─────────────────────────────────────────────────────
            auto empty() const -> bool { return this->values.empty(); }

            auto size() const -> size_type {
                return static_cast<size_type>(this->values.size());
            }

            auto back() -> int& { return this->values.back(); }

            auto back() const -> const int& { return this->values.back(); }

            void push_back(const int x) { this->values.push_back(x); }

            void emplace_back(const int x) { this->values.push_back(x); }

            void pop_back() { this->values.pop_back(); }
        };

        // ── `class open_stack` Definition ───────────────────────────────────
        // Uses the protected member, as classes derived from `std::stack`
        // can.
        template<typename T, typename Container = deque<T>>
        class open_stack : public stack<T, Container> {
        public:
            // ── Constructors ────────────────────────────────────────────────
            using stack<T, Container>::stack;

            // ── Methods ─────────────────────────────────────────────────────
            [[nodiscard]]
            auto container() const -> const Container& { return this->c; }
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_stack = stack<int>;

        using int_allocator = struct test_allocator<int>;

        using allocated_deque = deque<int, int_allocator>;

        using allocated_stack = open_stack<int, allocated_deque>;

        using adapted_containers = ::testing::Types<
            deque<int>,
            std::deque<int>,
            std::vector<int>,
            std::list<int>
        >;

        // ── Functions ───────────────────────────────────────────────────────
        // Pops every element, and returns them in the order they came out.
        template<typename Stack>
        [[nodiscard]]
        constexpr auto drain(Stack st) {
            std::vector<typename Stack::value_type> values;
            while (!st.empty()) {
                values.push_back(st.top());
                st.pop();
            }
            return values;
        }
    } // namespace

    TYPED_TEST_SUITE(container_tests, adapted_containers);

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, default_container) {
        static_assert(std::is_same_v<int_stack, stack<int, deque<int>>>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, come_from_container) {
        using container = std::vector<bool>;
        using flags = stack<bool, container>;

        static_assert(std::is_same_v<flags::value_type, bool>);
        static_assert(
            std::is_same_v<flags::reference, container::reference>
        );
        static_assert(
            std::is_same_v<flags::const_reference, container::const_reference>
        );
        static_assert(
            std::is_same_v<flags::size_type, container::size_type>
        );
        static_assert(std::is_same_v<flags::container_type, container>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_stack st;

        EXPECT_TRUE(st.empty());
        EXPECT_EQ(st.size(), 0u);
    }

    TEST_F(constructor_tests, container_constructor__copies) {
        const deque<int> values{2, 5, 1};

        const int_stack st(values);

        EXPECT_THAT(drain(st), ElementsAre(1, 5, 2));
        EXPECT_THAT(values, ElementsAre(2, 5, 1));
        static_assert(!std::is_convertible_v<const deque<int>&, int_stack>);
        static_assert(!std::is_convertible_v<deque<int>, int_stack>);
    }

    TEST_F(constructor_tests, container_constructor__moves) {
        std::vector<int> values{2, 5, 1};
        const int* const buffer = values.data();

        const open_stack<int, std::vector<int>> st(std::move(values));

        EXPECT_EQ(st.container().data(), buffer);
        EXPECT_THAT(drain(st), ElementsAre(1, 5, 2));
    }

    TEST_F(constructor_tests, iterator_constructor) {
        const std::vector<int> values{2, 5, 1};

        const int_stack st(values.begin(), values.end());

        EXPECT_THAT(drain(st), ElementsAre(1, 5, 2));
    }

    TEST_F(constructor_tests, iterator_constructor__input) {
        std::istringstream input("4 6 5");

        const int_stack st{
            std::istream_iterator<int>(input),
            std::istream_iterator<int>()
        };

        EXPECT_THAT(drain(st), ElementsAre(5, 6, 4));
    }

    TEST_F(constructor_tests, iterator_constructor__not_iterators) {
        static_assert(!std::is_constructible_v<int_stack, int, int>);

        SUCCEED();
    }

    TEST_F(constructor_tests, from_range_constructor) {
        auto evens =
            std::views::iota(0, 6) | std::views::filter([](const int x) {
                return x % 2 == 0;
            });

        const int_stack st(std::from_range, evens);

        EXPECT_THAT(drain(st), ElementsAre(4, 2, 0));
        static_assert(
            !std::is_constructible_v<
                int_stack,
                std::from_range_t,
                std::vector<std::string>
            >
        );
    }

    TEST_F(constructor_tests, allocator_constructors) {
        const int_allocator alloc(7);
        const std::vector<int> values{2, 5, 1};
        const allocated_deque others({3, 0}, int_allocator(1));
        const allocated_stack source(others);
        const auto check = [](
            const allocated_stack& st,
            const std::vector<int>& expected
        ) {
            EXPECT_EQ(st.container().get_allocator().id, 7);
            EXPECT_TRUE(std::ranges::equal(st.container(), expected));
        };

        check(allocated_stack(alloc), {});
        check(allocated_stack(others, alloc), {3, 0});
        check(allocated_stack(allocated_deque(others), alloc), {3, 0});
        check(
            allocated_stack(values.begin(), values.end(), alloc),
            {2, 5, 1}
        );
        check(allocated_stack(std::from_range, values, alloc), {2, 5, 1});
        static_assert(!std::is_convertible_v<int_allocator, allocated_stack>);
    }

    TEST_F(constructor_tests, allocator_constructors__from_stack) {
        using base = stack<int, allocated_deque>;
        base source(allocated_deque({3, 0}, int_allocator(1)));

        const base copy(source, int_allocator(2));
        const base moved(std::move(source), int_allocator(3));

        EXPECT_EQ(copy, moved);
        EXPECT_EQ(copy.top(), 0);
        EXPECT_EQ(copy.size(), 2u);
    }

    TEST_F(constructor_tests, allocator_constructors__need_support) {
        static_assert(!std::is_constructible_v<int_stack, int_allocator>);
        static_assert(
            !std::is_constructible_v<
                int_stack,
                const int_stack&,
                int_allocator
            >
        );
        static_assert(!std::uses_allocator_v<int_stack, int_allocator>);
        static_assert(std::uses_allocator_v<int_stack, std::allocator<int>>);

        SUCCEED();
    }

    TEST_F(constructor_tests, allocator_reaches_nested_stacks) {
        using inner = stack<int, containers::pmr::deque<int>>;
        std::pmr::monotonic_buffer_resource resource;
        // Fails any allocation that doesn't come from `resource`.
        std::pmr::memory_resource* const previous =
            std::pmr::set_default_resource(std::pmr::null_memory_resource());

        {
            stack<inner, containers::pmr::deque<inner>> outer(&resource);
            outer.emplace().push(1);

            EXPECT_EQ(outer.top().top(), 1);
        }
        std::pmr::set_default_resource(previous);
    }

    TEST_F(constructor_tests, copy_constructor) {
        int_stack source(std::from_range, std::vector{2, 5, 1});

        const int_stack copy = source;
        source.pop();

        EXPECT_THAT(drain(copy), ElementsAre(1, 5, 2));
        EXPECT_THAT(drain(source), ElementsAre(5, 2));
    }

    TEST_F(constructor_tests, move_constructor) {
        int_stack source(std::from_range, std::vector{2, 5, 1});
        const int* const top = &source.top();

        const int_stack moved = std::move(source);

        EXPECT_EQ(&moved.top(), top);
        EXPECT_THAT(drain(moved), ElementsAre(1, 5, 2));
        static_assert(std::is_nothrow_move_constructible_v<int_stack>);
    }

    // ── Deduction Guide Tests ───────────────────────────────────────────────
    TEST_F(deduction_guide_tests, containers) {
        const int_allocator alloc(1);
        const allocated_deque allocated({1}, alloc);

        const stack from_container(std::vector<int>{1});
        const stack with_allocator(allocated, alloc);
        const stack copy(from_container);

        static_assert(
            std::is_same_v<
                decltype(from_container),
                const stack<int, std::vector<int>>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(with_allocator),
                const stack<int, allocated_deque>
            >
        );
        // Copies the stack, rather than using it as a container.
        static_assert(
            std::is_same_v<decltype(copy), decltype(from_container)>
        );
    }

    TEST_F(deduction_guide_tests, iterators_and_ranges) {
        const std::list<int> values{1, 2};
        const auto first = values.begin();
        const auto last = values.end();
        const int_allocator alloc(1);

        const stack iterators(first, last);
        const stack iterators_alloc(first, last, alloc);
        const stack range(std::from_range, values);
        const stack range_alloc(std::from_range, values, alloc);

        static_assert(std::is_same_v<decltype(iterators), const int_stack>);
        static_assert(std::is_same_v<decltype(range), const int_stack>);
        static_assert(
            std::is_same_v<
                decltype(iterators_alloc),
                const stack<int, allocated_deque>
            >
        );
        static_assert(
            std::is_same_v<decltype(range_alloc), decltype(iterators_alloc)>
        );
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, assignment) {
        const int_stack source(std::from_range, std::vector{2, 5, 1});
        int_stack copied;
        copied.push(9);
        int_stack moved;
        moved.push(9);

        copied = source;
        moved = int_stack(source);

        EXPECT_THAT(drain(copied), ElementsAre(1, 5, 2));
        EXPECT_THAT(drain(moved), ElementsAre(1, 5, 2));
        EXPECT_EQ(source.size(), 3u);
        static_assert(std::is_nothrow_move_assignable_v<int_stack>);
    }

    TEST_F(operator_tests, comparisons__bottom_to_top) {
        const int_stack lesser(std::from_range, std::vector{1, 9});
        const int_stack greater(std::from_range, std::vector{2, 0});

        EXPECT_TRUE(lesser == int_stack(lesser));
        EXPECT_TRUE(lesser != greater);
        EXPECT_TRUE(lesser < greater);
        EXPECT_TRUE(lesser <= greater);
        EXPECT_FALSE(lesser > greater);
        EXPECT_FALSE(lesser >= greater);
        EXPECT_EQ(lesser <=> greater, std::strong_ordering::less);
        EXPECT_EQ(lesser <=> lesser, std::strong_ordering::equal);
    }

    TEST_F(operator_tests, comparisons__unordered) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        const stack<double> st(std::from_range, std::vector{nan});

        EXPECT_EQ(st <=> st, std::partial_ordering::unordered);
        EXPECT_FALSE(st == st);
        EXPECT_FALSE(st <= st);
    }

    TEST_F(operator_tests, comparisons__use_same_operator_of_container) {
        using odd_stack = stack<int, struct odd_container>;
        const odd_stack other;
        const auto truths = [&](const char truth) {
            const odd_stack st(odd_container{{}, truth});
            std::string result;
            result += st == other ? "=" : "";
            result += st != other ? "!" : "";
            result += st < other ? "<" : "";
            result += st > other ? ">" : "";
            result += st <= other ? "l" : "";
            result += st >= other ? "g" : "";
            return result;
        };

        for (const char truth : {'=', '!', '<', '>', 'l', 'g'}) {
            EXPECT_EQ(truths(truth), std::string(1, truth));
        }
        static_assert(!std::three_way_comparable<odd_stack>);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, top__can_be_changed) {
        int_stack st(std::from_range, std::vector{1, 2});

        st.top() = 7;

        EXPECT_THAT(drain(st), ElementsAre(7, 1));
        static_assert(std::is_same_v<decltype(st.top()), int&>);
        static_assert(
            std::is_same_v<decltype(std::as_const(st).top()), const int&>
        );
    }

    TEST_F(method_tests, push__copies_and_moves) {
        stack<std::string> st;
        const std::string copied = "a string too long to be stored inline";
        std::string moved = "the other string, which is also a long one";
        const char* const buffer = moved.data();

        st.push(copied);
        st.push(std::move(moved));

        EXPECT_EQ(st.top().data(), buffer);
        st.pop();
        EXPECT_EQ(st.top(), copied);
    }

    TEST_F(method_tests, push__own_element) {
        stack<std::string> st;
        st.push("a string too long to be stored inline");

        for (int i = 0; i < 100; ++i) {
            st.push(st.top());
        }

        EXPECT_EQ(st.size(), 101u);
        for (const std::string& value : drain(st)) {
            EXPECT_EQ(value, "a string too long to be stored inline");
        }
    }

    TEST_F(method_tests, emplace__returns_what_container_does) {
        stack<std::string> st;
        stack<int, struct odd_container> odd;

        std::string& value = st.emplace(3u, 'a');
        odd.emplace(4);

        EXPECT_EQ(&value, &st.top());
        EXPECT_EQ(value, "aaa");
        EXPECT_EQ(odd.top(), 4);
        static_assert(std::is_same_v<decltype(st.emplace()), std::string&>);
        static_assert(std::is_void_v<decltype(odd.emplace(1))>);
    }

    TEST_F(method_tests, push_range) {
        int_stack st(std::from_range, std::vector{2, 5});
        std::istringstream input("4 9");

        st.push_range(std::vector{1, 0});
        st.push_range(std::vector<int>());
        st.push_range(std::views::istream<int>(input));

        EXPECT_THAT(drain(st), ElementsAre(9, 4, 0, 1, 5, 2));
    }

    TEST_F(method_tests, push_range__without_append_range) {
        stack<int, struct odd_container> st;
        std::istringstream input("4 9");

        st.push_range(std::vector{1, 0});
        st.push_range(std::views::istream<int>(input));

        EXPECT_THAT(drain(st), ElementsAre(9, 4, 0, 1));
    }

    TEST_F(method_tests, push_range__moves_elements) {
        std::vector<std::unique_ptr<int>> values;
        values.push_back(std::make_unique<int>(1));
        values.push_back(std::make_unique<int>(2));
        stack<std::unique_ptr<int>> st;

        st.push_range(std::views::as_rvalue(values));

        EXPECT_EQ(*st.top(), 2);
        EXPECT_EQ(values[0], nullptr);
        static_assert(!std::is_copy_constructible_v<std::unique_ptr<int>>);
    }

    TEST_F(method_tests, swap__exchanges_elements) {
        int_stack lhs(std::from_range, std::vector{1, 2});
        int_stack rhs(std::from_range, std::vector{3});

        lhs.swap(rhs);

        EXPECT_THAT(drain(lhs), ElementsAre(3));
        EXPECT_THAT(drain(rhs), ElementsAre(2, 1));
        static_assert(noexcept(lhs.swap(rhs)));
    }

    TEST_F(method_tests, elements_behind_proxies) {
        stack<bool, std::vector<bool>> st;
        st.push(false);
        st.push_range(std::vector{true, true});
        st.top() = false;

        EXPECT_THAT(drain(st), ElementsAre(false, true, false));
    }

    // ── Container Tests ─────────────────────────────────────────────────────
    TYPED_TEST(container_tests, matches_std_stack) {
        std::mt19937 random(1);
        stack<int, TypeParam> st;
        std::stack<int> model;

        for (int step = 0; step < 20000; ++step) {
            // Grows for a while, then shrinks, over and over.
            const bool growing = step / 1000 % 2 == 0;
            const auto choice = random() % 10;
            const int value = static_cast<int>(random() % 500);
            if (step % 97 == 0) {
                const std::vector<int> values{value, value + 1, value + 2};
                st.push_range(values);
                for (const int x : values) {
                    model.push(x);
                }
            } else if (model.empty() || (choice < 7) == growing) {
                st.push(value);
                model.push(value);
            } else {
                st.pop();
                model.pop();
            }

            ASSERT_EQ(st.size(), model.size());
            ASSERT_EQ(st.empty(), model.empty());
            if (!model.empty()) {
                ASSERT_EQ(st.top(), model.top());
            }
        }

        while (!model.empty()) {
            ASSERT_EQ(st.top(), model.top());
            st.pop();
            model.pop();
        }
        EXPECT_TRUE(st.empty());
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, push__copy_throws) {
        const int live = throwing::live;
        {
            stack<struct throwing> st;
            st.emplace(1);
            st.emplace(2);
            const struct throwing value(9);

            EXPECT_THROW(st.push(value), std::runtime_error);

            // Nothing was added, so the stack is as it was.
            EXPECT_EQ(st.size(), 2u);
            EXPECT_EQ(st.top().value, 2);
        }
        EXPECT_EQ(throwing::live, live);
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, every_operation_at_compile_time) {
        static_assert([] {
            int_stack st(std::from_range, std::vector{3, 1});
            st.push(4);
            st.emplace(5) = 6;
            st.push_range(std::vector{9, 2});
            int_stack copy = st;
            int_stack other;
            swap(copy, other);
            copy = std::move(other);
            copy.pop();
            return drain(st) == std::vector{2, 9, 6, 4, 1, 3} &&
                copy.top() == 9 && copy.size() == 5 && copy < st &&
                copy != st && (copy <=> st) < 0;
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, swap__free_function) {
        struct unswappable : odd_container {
            unswappable() = default;
            unswappable(const unswappable&) = delete;
            auto operator=(const unswappable&) -> unswappable& = delete;
        };
        int_stack lhs(std::from_range, std::vector{1, 2});
        int_stack rhs(std::from_range, std::vector{3});

        using std::swap;
        swap(lhs, rhs);

        EXPECT_THAT(drain(lhs), ElementsAre(3));
        EXPECT_THAT(drain(rhs), ElementsAre(2, 1));
        static_assert(std::is_nothrow_swappable_v<int_stack>);
        static_assert(!std::is_swappable_v<stack<int, unswappable>>);
    }

    TEST_F(function_tests, incomplete_element_type) {
        struct tree root;
        root.children.push(tree{1, {}});
        root.children.push(tree{2, {}});

        EXPECT_EQ(root.children.top().value, 2);
    }

    TEST_F(function_tests, takes_no_more_space_than_container) {
        EXPECT_EQ(sizeof(int_stack), sizeof(deque<int>));
    }

#ifdef __cpp_lib_format_ranges
    TEST_F(function_tests, format__as_range) {
        const int_stack st(std::from_range, std::vector{1, 3});
        stack<std::string> strings;
        strings.push("a");

        EXPECT_EQ(std::format("{}", st), "[1, 3]");
        EXPECT_EQ(std::format("{:n:02}", st), "01, 03");
        EXPECT_EQ(std::format(L"{}", st), L"[1, 3]");
        EXPECT_EQ(std::format("{}", strings), "[\"a\"]");
        static_assert(!std::formattable<stack<struct throwing>, char>);
    }
#endif // #ifdef __cpp_lib_format_ranges
} // namespace containers::stack_testing
