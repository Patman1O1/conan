// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <compare>
#include <concepts>
#include <deque>
#include <initializer_list>
#include <iterator>
#include <list>
#include <memory>
#include <new>
#include <optional>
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
#include <containers/circular_inplace_vector.hpp>

namespace containers::circular_inplace_vector_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::circular_inplace_vector;
    using ::testing::ElementsAre;
    using ::testing::ElementsAreArray;
    using ::testing::IsEmpty;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class layout_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class exception_tests : public ::testing::Test {};

        class constexpr_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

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
        };

        // ── `struct boxed` Definition ───────────────────────────────────────
        // Owns heap memory, and works in constant expressions, where a leak
        // or a double free doesn't compile.
        struct boxed {
            // ── Fields ──────────────────────────────────────────────────────
            int* value;

            // ── Constructors ────────────────────────────────────────────────
            constexpr boxed(const int value) : value(new int(value)) {}

            constexpr boxed(const struct boxed& other)
                : value(new int(*other.value)) {}

            constexpr boxed(struct boxed&& other) noexcept
                : value(std::exchange(other.value, nullptr)) {}

            // ── Destructor ──────────────────────────────────────────────────
            constexpr ~boxed() { delete this->value; }

            // ── Operators ───────────────────────────────────────────────────
            constexpr auto operator=(struct boxed other) noexcept
                -> struct boxed& {
                std::swap(this->value, other.value);
                return *this;
            }

            [[nodiscard]]
            friend constexpr auto operator==(
                const struct boxed& lhs,
                const struct boxed& rhs
            ) noexcept -> bool {
                return *lhs.value == *rhs.value;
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
        // Has neither `==`, `<` nor `<=>`.
        struct unordered {
            // ── Fields ──────────────────────────────────────────────────────
            int value;
        };

        // ── `struct immovable` Definition ───────────────────────────────────
        // Can't be copied, moved or default-constructed.
        struct immovable {
            // ── Fields ──────────────────────────────────────────────────────
            int value;

            // ── Constructors ────────────────────────────────────────────────
            explicit immovable(const int value) noexcept : value(value) {}

            immovable(const struct immovable&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const struct immovable&)
                -> struct immovable& = delete;
        };

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_vector = circular_inplace_vector<int, 5>;

        using empty_vector = circular_inplace_vector<int, 0>;

        using string_vector = circular_inplace_vector<std::string, 4>;

        using move_only_vector =
            circular_inplace_vector<std::unique_ptr<int>, 3>;

        using throwing_vector = circular_inplace_vector<struct throwing, 6>;

        // ── Functions ───────────────────────────────────────────────────────
        // A vector of `values` whose first element is in slot `start`, so
        // that tests can make the elements wrap.
        template<typename V>
        [[nodiscard]]
        constexpr auto starting_at(
            const std::size_t start,
            const std::initializer_list<typename V::value_type> values
        ) -> V {
            V result;
            for (std::size_t i = 0; i < start; ++i) {
                result.push_back(*values.begin());
                result.pop_front();
            }
            result.append_range(values);
            return result;
        }

        // A single-pass range of `values`, so code paths for input-only
        // iterators get tested.
        [[nodiscard]]
        auto input_of(const std::string& values) -> std::istringstream {
            return std::istringstream(values);
        }

        // Every element, by position.
        template<typename V>
        [[nodiscard]]
        auto values_of(const V& vec) -> std::vector<int> {
            std::vector<int> result;
            for (std::size_t i = 0; i < vec.size(); ++i) {
                result.push_back(vec[i].value);
            }
            return result;
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, match_inplace_vector) {
        static_assert(std::is_same_v<int_vector::value_type, int>);
        static_assert(std::is_same_v<int_vector::pointer, int*>);
        static_assert(std::is_same_v<int_vector::const_pointer, const int*>);
        static_assert(std::is_same_v<int_vector::reference, int&>);
        static_assert(
            std::is_same_v<int_vector::const_reference, const int&>
        );
        static_assert(std::is_same_v<int_vector::size_type, std::size_t>);
        static_assert(
            std::is_same_v<int_vector::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reverse_iterator__reverses_iterator) {
        static_assert(
            std::is_same_v<
                int_vector::reverse_iterator,
                std::reverse_iterator<int_vector::iterator>
            >
        );
        static_assert(
            std::is_same_v<
                int_vector::const_reverse_iterator,
                std::reverse_iterator<int_vector::const_iterator>
            >
        );

        SUCCEED();
    }

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, size__is_buffer_start_and_size) {
        static_assert(
            sizeof(circular_inplace_vector<std::size_t, 4>) ==
            6 * sizeof(std::size_t)
        );

        SUCCEED();
    }

    TEST_F(layout_tests, trivial__when_elements_are) {
        static_assert(std::is_trivially_copyable_v<int_vector>);
        static_assert(std::is_trivially_copy_constructible_v<int_vector>);
        static_assert(std::is_trivially_move_constructible_v<int_vector>);
        static_assert(std::is_trivially_copy_assignable_v<int_vector>);
        static_assert(std::is_trivially_move_assignable_v<int_vector>);
        static_assert(std::is_trivially_destructible_v<int_vector>);

        static_assert(!std::is_trivially_copy_constructible_v<string_vector>);
        static_assert(!std::is_trivially_move_constructible_v<string_vector>);
        static_assert(!std::is_trivially_destructible_v<string_vector>);

        SUCCEED();
    }

    TEST_F(layout_tests, zero_capacity__is_empty_and_trivial) {
        using vector = circular_inplace_vector<std::unique_ptr<int>, 0>;

        static_assert(std::is_empty_v<vector>);
        static_assert(std::is_trivially_copyable_v<vector>);
        static_assert(std::is_trivially_default_constructible_v<vector>);
        static_assert(std::is_empty_v<empty_vector>);

        SUCCEED();
    }

    TEST_F(layout_tests, is_random_access_range) {
        static_assert(std::ranges::random_access_range<int_vector>);
        static_assert(std::ranges::random_access_range<const int_vector>);
        static_assert(std::ranges::sized_range<int_vector>);
        static_assert(std::ranges::common_range<int_vector>);
        static_assert(std::ranges::random_access_range<empty_vector>);
        static_assert(!std::ranges::contiguous_range<int_vector>);

        SUCCEED();
    }

    TEST_F(layout_tests, noexcept__matches_inplace_vector) {
        static_assert(std::is_nothrow_default_constructible_v<string_vector>);
        static_assert(std::is_nothrow_move_constructible_v<string_vector>);
        static_assert(std::is_nothrow_move_assignable_v<string_vector>);
        static_assert(std::is_nothrow_swappable_v<string_vector>);

        static_assert(!std::is_nothrow_move_constructible_v<throwing_vector>);
        static_assert(!std::is_nothrow_move_assignable_v<throwing_vector>);
        static_assert(!std::is_nothrow_swappable_v<throwing_vector>);

        static_assert(
            std::is_nothrow_swappable_v<
                circular_inplace_vector<struct throwing, 0>
            >
        );

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_empty) {
        const int_vector vec;

        EXPECT_TRUE(vec.empty());
        EXPECT_EQ(vec.size(), 0);
        EXPECT_EQ(vec.begin(), vec.end());
    }

    TEST_F(constructor_tests, default_constructor__makes_no_elements) {
        const circular_inplace_vector<struct immovable, 3> vec;

        EXPECT_TRUE(vec.empty());
    }

    TEST_F(constructor_tests, count_constructor__value_initializes) {
        EXPECT_THAT(int_vector(3), ElementsAre(0, 0, 0));
        EXPECT_THAT(int_vector(5).size(), 5);
        EXPECT_THROW(int_vector(6), std::bad_alloc);
        EXPECT_THAT(empty_vector(0), IsEmpty());
        EXPECT_THROW(empty_vector(1), std::bad_alloc);
        static_assert(!std::is_convertible_v<std::size_t, int_vector>);
    }

    TEST_F(constructor_tests, fill_constructor__copies_value) {
        EXPECT_THAT(int_vector(3, 7), ElementsAre(7, 7, 7));
        EXPECT_THROW(int_vector(6, 7), std::bad_alloc);
    }

    TEST_F(constructor_tests, iterator_constructor__copies_range) {
        const std::list<int> values{1, 2, 3};
        const std::list<int> too_many(6);

        EXPECT_THAT(
            int_vector(values.begin(), values.end()),
            ElementsAre(1, 2, 3)
        );
        EXPECT_THROW(
            int_vector(too_many.begin(), too_many.end()),
            std::bad_alloc
        );
    }

    TEST_F(constructor_tests, iterator_constructor__input_iterator) {
        std::istringstream in = input_of("1 2 3");
        std::istringstream too_many = input_of("1 2 3 4 5 6");
        const std::istream_iterator<int> end;

        EXPECT_THAT(
            int_vector(std::istream_iterator<int>(in), end),
            ElementsAre(1, 2, 3)
        );
        EXPECT_THROW(
            int_vector(std::istream_iterator<int>(too_many), end),
            std::bad_alloc
        );
    }

    TEST_F(constructor_tests, range_constructor__copies_range) {
        const std::array<int, 5> values{1, 2, 3, 4, 5};
        std::istringstream in = input_of("1 2");

        EXPECT_THAT(
            int_vector(std::from_range, values),
            ElementsAre(1, 2, 3, 4, 5)
        );
        EXPECT_THAT(
            int_vector(std::from_range, std::views::istream<int>(in)),
            ElementsAre(1, 2)
        );
        EXPECT_THROW(
            int_vector(std::from_range, std::views::iota(0, 6)),
            std::bad_alloc
        );
    }

    TEST_F(constructor_tests, initializer_list_constructor) {
        EXPECT_THAT((int_vector{1, 2, 3}), ElementsAre(1, 2, 3));
        EXPECT_THROW((int_vector{1, 2, 3, 4, 5, 6}), std::bad_alloc);
    }

    TEST_F(constructor_tests, copy_constructor__copies_wrapped) {
        const auto ints = starting_at<int_vector>(3, {1, 2, 3, 4});
        const auto strings = starting_at<string_vector>(3, {"a", "b", "c"});

        const int_vector int_copy(ints);
        const string_vector string_copy(strings);

        EXPECT_THAT(int_copy, ElementsAre(1, 2, 3, 4));
        EXPECT_THAT(string_copy, ElementsAre("a", "b", "c"));
        EXPECT_THAT(strings, ElementsAre("a", "b", "c"));
    }

    TEST_F(constructor_tests, move_constructor__moves_elements) {
        move_only_vector source;
        source.push_back(std::make_unique<int>(1));
        source.push_front(std::make_unique<int>(0));

        const move_only_vector vec(std::move(source));

        ASSERT_EQ(vec.size(), 2);
        EXPECT_EQ(*vec[0], 0);
        EXPECT_EQ(*vec[1], 1);

        // As with `std::inplace_vector`, the elements are moved-from, not
        // removed.
        EXPECT_EQ(source.size(), 2);
        EXPECT_EQ(source[0], nullptr);
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, destroys_only_elements) {
        throwing::live = 0;
        {
            auto vec = starting_at<throwing_vector>(4, {1, 2, 3, 4});

            EXPECT_EQ(throwing::live, 4);

            vec.pop_front();
            vec.pop_back();

            EXPECT_EQ(throwing::live, 2);
        }
        EXPECT_EQ(throwing::live, 0);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__grows_and_shrinks) {
        const auto longer = starting_at<string_vector>(2, {"a", "b", "c"});
        const string_vector shorter{"z"};
        string_vector vec{"x", "y"};

        vec = longer;
        EXPECT_THAT(vec, ElementsAre("a", "b", "c"));

        vec = shorter;
        EXPECT_THAT(vec, ElementsAre("z"));

        const string_vector& alias = vec;
        vec = alias;
        EXPECT_THAT(vec, ElementsAre("z"));
    }

    TEST_F(operator_tests, move_assignment__moves_elements) {
        move_only_vector source;
        source.push_back(std::make_unique<int>(1));
        source.push_back(std::make_unique<int>(2));
        move_only_vector vec;
        vec.push_back(std::make_unique<int>(9));

        vec = std::move(source);

        ASSERT_EQ(vec.size(), 2);
        EXPECT_EQ(*vec[0], 1);
        EXPECT_EQ(*vec[1], 2);
    }

    TEST_F(operator_tests, initializer_list_assignment) {
        int_vector vec{1, 2};

        vec = {3, 4, 5};

        EXPECT_THAT(vec, ElementsAre(3, 4, 5));
        EXPECT_THROW((vec = {1, 2, 3, 4, 5, 6}), std::bad_alloc);
        EXPECT_THAT(vec, ElementsAre(3, 4, 5));
    }

    TEST_F(operator_tests, subscript__wraps_around) {
        auto vec = starting_at<int_vector>(4, {1, 2, 3});

        EXPECT_EQ(vec[0], 1);
        EXPECT_EQ(vec[2], 3);
        EXPECT_EQ(vec[3], 1);
        EXPECT_EQ(std::as_const(vec)[7], 2);

        vec[1] = 9;

        EXPECT_THAT(vec, ElementsAre(1, 9, 3));
    }

    TEST_F(operator_tests, equality__ignores_start) {
        const int_vector vec{1, 2, 3};

        EXPECT_EQ(vec, starting_at<int_vector>(3, {1, 2, 3}));
        EXPECT_NE(vec, (int_vector{1, 2}));
        EXPECT_NE(vec, (int_vector{1, 2, 4}));
        static_assert(
            !std::equality_comparable<
                circular_inplace_vector<struct unordered, 2>
            >
        );
    }

    TEST_F(operator_tests, three_way__is_lexicographical) {
        const auto vec = starting_at<int_vector>(4, {1, 2, 3});

        EXPECT_LT(vec, (int_vector{1, 3}));
        EXPECT_GT(vec, (int_vector{1, 2}));
        EXPECT_EQ(vec <=> (int_vector{1, 2, 3}), std::strong_ordering::equal);
    }

    TEST_F(operator_tests, three_way__less_only) {
        using vector = circular_inplace_vector<struct less_only, 2>;
        const vector lhs{{1}, {2}};
        const vector rhs{{1}, {3}};

        EXPECT_TRUE(lhs < rhs);
        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        static_assert(
            !std::three_way_comparable<
                circular_inplace_vector<struct unordered, 2>
            >
        );
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, capacity__is_static) {
        static_assert(int_vector::capacity() == 5);
        static_assert(int_vector::max_size() == 5);
        static_assert(empty_vector::capacity() == 0);

        EXPECT_NO_THROW(int_vector::reserve(5));
        EXPECT_THROW(int_vector::reserve(6), std::bad_alloc);
        int_vector::shrink_to_fit();
    }

    TEST_F(method_tests, assign__count_and_value) {
        auto vec = starting_at<int_vector>(3, {1, 2, 3});

        vec.assign(5, 7);
        EXPECT_THAT(vec, ElementsAre(7, 7, 7, 7, 7));

        vec.assign(2, 8);
        EXPECT_THAT(vec, ElementsAre(8, 8));

        EXPECT_THROW(vec.assign(6, 9), std::bad_alloc);
        EXPECT_THAT(vec, ElementsAre(8, 8));
    }

    TEST_F(method_tests, assign__ranges) {
        const std::list<int> values{4, 5, 6};
        std::istringstream in = input_of("7 8");
        int_vector vec{1, 2};

        vec.assign(values.begin(), values.end());
        EXPECT_THAT(vec, ElementsAre(4, 5, 6));

        vec.assign({1});
        EXPECT_THAT(vec, ElementsAre(1));

        vec.assign_range(values);
        EXPECT_THAT(vec, ElementsAre(4, 5, 6));

        vec.assign_range(std::views::istream<int>(in));
        EXPECT_THAT(vec, ElementsAre(7, 8));

        EXPECT_THROW(vec.assign_range(std::views::iota(0, 6)), std::bad_alloc);
        EXPECT_THAT(vec, ElementsAre(7, 8));
    }

    TEST_F(method_tests, at__throws_when_out_of_range) {
        auto vec = starting_at<int_vector>(4, {1, 2});

        EXPECT_EQ(vec.at(1), 2);
        EXPECT_EQ(std::as_const(vec).at(0), 1);
        EXPECT_THROW((void)vec.at(2), std::out_of_range);
        EXPECT_THROW((void)std::as_const(vec).at(2), std::out_of_range);
        EXPECT_THROW((void)empty_vector().at(0), std::out_of_range);
    }

    TEST_F(method_tests, front_and_back) {
        auto vec = starting_at<int_vector>(4, {1, 2, 3});

        EXPECT_EQ(vec.front(), 1);
        EXPECT_EQ(vec.back(), 3);
        EXPECT_EQ(&std::as_const(vec).front(), &vec[0]);
        EXPECT_EQ(&std::as_const(vec).back(), &vec[2]);
    }

    TEST_F(method_tests, iterators__walk_in_order) {
        const auto vec = starting_at<int_vector>(3, {1, 2, 3, 4});

        EXPECT_THAT(
            std::vector<int>(vec.cbegin(), vec.cend()),
            ElementsAre(1, 2, 3, 4)
        );
        EXPECT_THAT(
            std::vector<int>(vec.crbegin(), vec.crend()),
            ElementsAre(4, 3, 2, 1)
        );
    }

    TEST_F(method_tests, resize__grows_and_shrinks) {
        auto vec = starting_at<int_vector>(3, {1, 2, 3});

        vec.resize(4);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 0));

        vec.resize(2);
        EXPECT_THAT(vec, ElementsAre(1, 2));

        vec.resize(5, 9);
        EXPECT_THAT(vec, ElementsAre(1, 2, 9, 9, 9));

        EXPECT_THROW(vec.resize(6), std::bad_alloc);
        EXPECT_THAT(vec, ElementsAre(1, 2, 9, 9, 9));
    }

    TEST_F(method_tests, push_back__returns_reference) {
        string_vector vec;
        const std::string value = "b";

        const std::string* added = &vec.push_back("a");
        EXPECT_EQ(added, &vec[0]);
        added = &vec.push_back(value);
        EXPECT_EQ(added, &vec[1]);
        added = &vec.emplace_back(2, 'c');
        EXPECT_EQ(added, &vec[2]);
        EXPECT_THAT(vec, ElementsAre("a", "b", "cc"));
        static_assert(
            std::is_same_v<decltype(vec.push_back(value)), std::string&>
        );
    }

    TEST_F(method_tests, push_back__throws_when_full) {
        int_vector vec{1, 2, 3, 4, 5};
        empty_vector none;

        EXPECT_THROW(vec.push_back(6), std::bad_alloc);
        EXPECT_THROW(vec.emplace_back(6), std::bad_alloc);
        EXPECT_THROW(none.push_back(1), std::bad_alloc);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5));
    }

    TEST_F(method_tests, emplace_back__immovable) {
        circular_inplace_vector<struct immovable, 2> vec;

        vec.emplace_back(2);
        vec.emplace_front(1);

        EXPECT_EQ(vec[0].value, 1);
        EXPECT_EQ(vec[1].value, 2);
    }

    TEST_F(method_tests, try_push_back__returns_optional_reference) {
        circular_inplace_vector<int, 2> vec;

        const auto first = vec.try_push_back(1);
        ASSERT_TRUE(first.has_value());
        EXPECT_EQ(&*first, &vec[0]);

        *vec.try_emplace_back(2) = 3;

        EXPECT_THAT(vec, ElementsAre(1, 3));
        EXPECT_FALSE(vec.try_push_back(4));
        EXPECT_TRUE(vec.try_emplace_back(4) == std::nullopt);
        EXPECT_THAT(vec, ElementsAre(1, 3));
        EXPECT_FALSE(empty_vector().try_push_back(1));
    }

    TEST_F(method_tests, try_push__leaves_value_when_full) {
        circular_inplace_vector<std::unique_ptr<int>, 1> vec;
        vec.push_back(std::make_unique<int>(1));
        std::unique_ptr<int> value = std::make_unique<int>(2);

        EXPECT_FALSE(vec.try_push_back(std::move(value)));
        EXPECT_FALSE(vec.try_push_front(std::move(value)));
        ASSERT_NE(value, nullptr);
        EXPECT_EQ(*value, 2);
    }

    TEST_F(method_tests, unchecked_push_back__appends) {
        string_vector vec;
        const std::string value = "a";

        const std::string* added = &vec.unchecked_push_back(value);
        EXPECT_EQ(added, &vec[0]);
        added = &vec.unchecked_push_back("b");
        EXPECT_EQ(added, &vec[1]);
        added = &vec.unchecked_emplace_back(1, 'c');
        EXPECT_EQ(added, &vec[2]);
        EXPECT_THAT(vec, ElementsAre("a", "b", "c"));
    }

    TEST_F(method_tests, append_range__all_or_nothing) {
        std::istringstream in = input_of("3 4");
        std::istringstream too_many = input_of("5 6 7");
        int_vector vec{1, 2};

        vec.append_range(std::views::istream<int>(in));
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4));

        EXPECT_THROW(
            vec.append_range(std::views::istream<int>(too_many)),
            std::bad_alloc
        );
        EXPECT_THROW(
            vec.append_range(std::views::iota(0, 2)),
            std::bad_alloc
        );
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4));
    }

    TEST_F(method_tests, push_front__wraps_to_end_of_buffer) {
        string_vector vec{"c"};
        const std::string value = "b";

        const std::string* added = &vec.push_front(value);
        EXPECT_EQ(added, &vec[0]);
        added = &vec.emplace_front(1, 'a');
        EXPECT_EQ(added, &vec[0]);
        EXPECT_THAT(vec, ElementsAre("a", "b", "c"));

        added = &*vec.try_push_front("z");
        EXPECT_EQ(added, &vec[0]);
        EXPECT_THROW(vec.push_front("y"), std::bad_alloc);
        EXPECT_FALSE(vec.try_emplace_front("y"));
        EXPECT_THAT(vec, ElementsAre("z", "a", "b", "c"));
    }

    TEST_F(method_tests, front_changes__keep_references) {
        string_vector vec{"a", "b"};
        const std::string* const b = &vec[1];

        vec.push_front("z");
        vec.pop_front();
        vec.pop_front();

        EXPECT_EQ(&vec[0], b);
        EXPECT_EQ(*b, "b");
    }

    TEST_F(method_tests, prepend_range__keeps_order) {
        int_vector vec{4, 5};

        vec.prepend_range(std::array{2, 3});
        EXPECT_THAT(vec, ElementsAre(2, 3, 4, 5));

        vec.prepend_range(std::array{1});
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5));

        EXPECT_THROW(vec.prepend_range(std::array{0}), std::bad_alloc);
        EXPECT_THAT(vec, ElementsAre(1, 2, 3, 4, 5));
    }

    TEST_F(method_tests, push_back_overwrite__keeps_latest) {
        circular_inplace_vector<std::string, 3> vec;

        for (const std::string value : {"a", "b", "c", "d"}) {
            const std::string* added = &vec.push_back_overwrite(value);
            EXPECT_EQ(added, &vec.back());
        }
        EXPECT_THAT(vec, ElementsAre("b", "c", "d"));

        vec.push_back_overwrite(vec[1]);
        EXPECT_THAT(vec, ElementsAre("c", "d", "c"));
    }

    TEST_F(method_tests, push_front_overwrite__keeps_latest) {
        circular_inplace_vector<std::string, 3> vec;

        for (const std::string value : {"a", "b", "c", "d"}) {
            const std::string* added = &vec.push_front_overwrite(value);
            EXPECT_EQ(added, &vec.front());
        }
        EXPECT_THAT(vec, ElementsAre("d", "c", "b"));

        vec.push_front_overwrite("e");
        EXPECT_THAT(vec, ElementsAre("e", "d", "c"));
    }

    TEST_F(method_tests, emplace__at_every_position) {
        for (std::size_t start = 0; start < 5; ++start) {
            for (std::ptrdiff_t pos = 0; pos <= 3; ++pos) {
                auto vec = starting_at<int_vector>(start, {1, 2, 3});
                std::deque<int> expected{1, 2, 3};

                const auto it = vec.emplace(vec.cbegin() + pos, 9);
                expected.insert(expected.begin() + pos, 9);

                EXPECT_EQ(it - vec.begin(), pos);
                EXPECT_THAT(vec, ElementsAreArray(expected));
            }
        }
    }

    TEST_F(method_tests, insert__argument_may_be_element) {
        auto vec = starting_at<string_vector>(3, {"a", "b"});

        vec.insert(vec.begin(), vec[1]);
        EXPECT_THAT(vec, ElementsAre("b", "a", "b"));

        vec.pop_back();
        vec.insert(vec.begin(), 2, vec[1]);
        EXPECT_THAT(vec, ElementsAre("a", "a", "b", "a"));
    }

    TEST_F(method_tests, insert__count_and_ranges) {
        const std::list<int> values{7, 8};
        std::istringstream in = input_of("5 6");
        auto vec = starting_at<int_vector>(4, {1, 2});

        auto it = vec.insert(vec.begin() + 1, values.begin(), values.end());
        EXPECT_EQ(*it, 7);
        EXPECT_THAT(vec, ElementsAre(1, 7, 8, 2));

        it = vec.insert(vec.begin(), {0});
        EXPECT_EQ(it, vec.begin());
        EXPECT_THAT(vec, ElementsAre(0, 1, 7, 8, 2));

        it = vec.insert(vec.begin() + 2, 0, 9);
        EXPECT_EQ(it - vec.begin(), 2);

        vec = {1, 2};
        vec.insert_range(vec.begin() + 1, std::views::istream<int>(in));
        EXPECT_THAT(vec, ElementsAre(1, 5, 6, 2));

        EXPECT_THROW(vec.insert(vec.begin(), 2, 9), std::bad_alloc);
        EXPECT_THROW(vec.insert_range(vec.begin(), values), std::bad_alloc);
        EXPECT_THAT(vec, ElementsAre(1, 5, 6, 2));
    }

    TEST_F(method_tests, insert__keeps_iterators_before_position) {
        auto vec = starting_at<int_vector>(4, {1, 2, 3});
        const auto it = vec.begin();

        vec.insert(vec.begin() + 1, 9);
        vec.push_back(4);
        vec.erase(vec.begin() + 1);

        EXPECT_EQ(it, vec.begin());
        EXPECT_EQ(it[1], 2);
    }

    TEST_F(method_tests, erase__one_and_range) {
        auto vec = starting_at<string_vector>(2, {"a", "b", "c", "d"});

        auto it = vec.erase(vec.cbegin() + 1);
        EXPECT_EQ(*it, "c");
        EXPECT_THAT(vec, ElementsAre("a", "c", "d"));

        it = vec.erase(vec.cbegin(), vec.cbegin());
        EXPECT_EQ(it, vec.begin());
        EXPECT_EQ(vec.size(), 3);

        it = vec.erase(vec.cbegin() + 1, vec.cend());
        EXPECT_EQ(it, vec.end());
        EXPECT_THAT(vec, ElementsAre("a"));
    }

    TEST_F(method_tests, clear__then_reuse) {
        auto vec = starting_at<string_vector>(3, {"a", "b"});

        vec.clear();
        EXPECT_TRUE(vec.empty());

        vec.push_front("c");
        EXPECT_THAT(vec, ElementsAre("c"));
    }

    TEST_F(method_tests, rotate__every_start_size_and_distance) {
        for (std::size_t start = 0; start < 5; ++start) {
            for (std::size_t size = 0; size <= 5; ++size) {
                for (std::size_t k = 0; k <= 11; ++k) {
                    circular_inplace_vector<std::unique_ptr<int>, 5> vec;
                    std::deque<int> expected;
                    for (std::size_t i = 0; i < start; ++i) {
                        vec.push_back(nullptr);
                        vec.pop_front();
                    }
                    for (std::size_t i = 0; i < size; ++i) {
                        const int value = static_cast<int>(i);
                        vec.push_back(std::make_unique<int>(value));
                        expected.push_back(value);
                    }

                    vec.rotate_left(k);
                    for (std::size_t i = 0; i < k && size != 0; ++i) {
                        expected.push_back(expected.front());
                        expected.pop_front();
                    }
                    ASSERT_EQ(vec.size(), size);
                    for (std::size_t i = 0; i < size; ++i) {
                        ASSERT_EQ(*vec[i], expected[i]);
                    }

                    vec.rotate_right(k);
                    for (std::size_t i = 0; i < size; ++i) {
                        ASSERT_EQ(*vec[i], static_cast<int>(i));
                    }
                }
            }
        }
    }

    TEST_F(method_tests, make_contiguous__every_start_and_size) {
        for (std::size_t start = 0; start < 5; ++start) {
            for (std::size_t size = 0; size <= 5; ++size) {
                circular_inplace_vector<std::string, 5> vec;
                for (std::size_t i = 0; i < start; ++i) {
                    vec.push_back("");
                    vec.pop_front();
                }
                for (std::size_t i = 0; i < size; ++i) {
                    vec.push_back(std::to_string(i));
                }
                const auto before = vec;

                const std::span<std::string> elements = vec.make_contiguous();

                EXPECT_EQ(vec, before);
                ASSERT_EQ(elements.size(), size);
                for (std::size_t i = 0; i < size; ++i) {
                    EXPECT_EQ(&elements[i], &vec[i]);
                    EXPECT_EQ(elements[i], std::to_string(i));
                }
            }
        }
    }

    TEST_F(method_tests, swap__different_sizes) {
        auto lhs = starting_at<string_vector>(3, {"a", "b", "c"});
        string_vector rhs{"z"};

        lhs.swap(rhs);
        EXPECT_THAT(lhs, ElementsAre("z"));
        EXPECT_THAT(rhs, ElementsAre("a", "b", "c"));

        swap(lhs, rhs);
        EXPECT_THAT(lhs, ElementsAre("a", "b", "c"));
        EXPECT_THAT(rhs, ElementsAre("z"));

        lhs.swap(lhs);
        EXPECT_THAT(lhs, ElementsAre("a", "b", "c"));
    }

    // Compares a long run of random changes with the same ones made to a
    // `std::deque`.
    TEST_F(method_tests, random_operations__match_deque) {
        std::mt19937 random(42);
        circular_inplace_vector<std::string, 7> vec;
        std::deque<std::string> expected;

        for (int step = 0; step < 20'000; ++step) {
            const std::string value(1 + random() % 40, 'a' + random() % 26);
            const auto pos = static_cast<std::ptrdiff_t>(
                random() % (expected.size() + 1)
            );
            const bool full = expected.size() == 7;

            switch (random() % 7) {
            case 0:
                ASSERT_EQ(vec.try_push_back(value).has_value(), !full);
                if (!full) {
                    expected.push_back(value);
                }
                break;
            case 1:
                ASSERT_EQ(vec.try_push_front(value).has_value(), !full);
                if (!full) {
                    expected.push_front(value);
                }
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
                if (!full) {
                    vec.insert(vec.begin() + pos, value);
                    expected.insert(expected.begin() + pos, value);
                }
                break;
            case 5:
                vec.erase(vec.begin() + pos, vec.end());
                expected.erase(expected.begin() + pos, expected.end());
                break;
            default:
                vec.push_back_overwrite(value);
                if (full) {
                    expected.pop_front();
                }
                expected.push_back(value);
                break;
            }

            ASSERT_TRUE(std::ranges::equal(vec, expected)) << step;
        }
    }

    // ── Exception Tests ─────────────────────────────────────────────────────
    TEST_F(exception_tests, constructor__destroys_made_elements) {
        const std::array<struct throwing, 3> values{1, 2, 3};
        throwing::live = 0;
        throwing::countdown = 3;

        EXPECT_THROW(
            throwing_vector(values.begin(), values.end()),
            std::runtime_error
        );

        throwing::countdown = -1;
        EXPECT_EQ(throwing::live, 0);
    }

    TEST_F(exception_tests, strong_guarantees) {
        const std::array<struct throwing, 3> values{7, 8, 9};
        const struct throwing value(5);
        auto vec = starting_at<throwing_vector>(4, {1, 2});

        const auto expect_unchanged = [&](const int countdown, auto&& change) {
            const int live = throwing::live;
            throwing::countdown = countdown;
            EXPECT_THROW(change(), std::runtime_error);
            throwing::countdown = -1;
            EXPECT_EQ(throwing::live, live);
            EXPECT_THAT(values_of(vec), ElementsAre(1, 2));
        };

        expect_unchanged(1, [&] { vec.push_back(value); });
        expect_unchanged(1, [&] { vec.push_front(value); });
        expect_unchanged(1, [&] { (void)vec.try_push_back(value); });
        expect_unchanged(1, [&] { vec.unchecked_push_back(value); });
        expect_unchanged(3, [&] { vec.append_range(values); });
        expect_unchanged(3, [&] { vec.resize(5, value); });
        expect_unchanged(2, [&] { vec.insert_range(vec.begin(), values); });
    }

    // Whichever copy or move throws, no element is lost track of, and the
    // ones before the position are unchanged.
    TEST_F(exception_tests, basic_guarantees) {
        const std::array<struct throwing, 2> values{7, 8};
        const int outside = throwing::live;

        const auto expect_consistent = [&](auto&& change) {
            bool threw = true;
            for (int countdown = 1; threw; ++countdown) {
                {
                    auto vec = starting_at<throwing_vector>(4, {1, 2, 3, 4});
                    throwing::countdown = countdown;
                    try {
                        change(vec);
                        threw = false;
                    } catch (const std::runtime_error&) {
                    }
                    throwing::countdown = -1;

                    EXPECT_EQ(
                        throwing::live,
                        outside + static_cast<int>(vec.size())
                    );
                }
                EXPECT_EQ(throwing::live, outside);
            }
        };
        const auto expect_prefix = [](const throwing_vector& vec) {
            EXPECT_GE(vec.size(), 2);
            EXPECT_EQ(vec[0].value, 1);
            EXPECT_EQ(vec[1].value, 2);
        };

        expect_consistent([&](throwing_vector& vec) {
            try {
                vec.insert(vec.begin() + 2, values[0]);
            } catch (...) {
                expect_prefix(vec);
                throw;
            }
        });
        expect_consistent([&](throwing_vector& vec) {
            try {
                vec.insert_range(vec.begin() + 2, values);
            } catch (...) {
                expect_prefix(vec);
                throw;
            }
        });
        expect_consistent([](throwing_vector& vec) {
            vec.erase(vec.begin(), vec.begin() + 2);
        });
        expect_consistent([](throwing_vector& vec) { vec.rotate_left(1); });
        expect_consistent([](throwing_vector& vec) { vec.rotate_right(1); });
        expect_consistent([](throwing_vector& vec) {
            (void)vec.make_contiguous();
        });
        expect_consistent([&](throwing_vector& vec) {
            vec.prepend_range(values);
        });
        expect_consistent([&](throwing_vector& vec) {
            vec.assign_range(values);
        });
    }

    // ── Constexpr Tests ─────────────────────────────────────────────────────
    TEST_F(constexpr_tests, constant__trivial_elements) {
        static constexpr auto vec = starting_at<int_vector>(4, {1, 2, 3});
        static constexpr int_vector copy = vec;
        static constexpr string_vector none;

        static_assert(vec.size() == 3);
        static_assert(vec[0] == 1 && vec.back() == 3);
        static_assert(copy == vec);
        static_assert(none.empty());

        SUCCEED();
    }

    // Makes no `std::initializer_list<boxed>`, because GCC 14 destroys its
    // elements twice in constant expressions, even for a `std::vector`.
    TEST_F(constexpr_tests, changes__non_trivial_elements) {
        static_assert([] {
            using vector = circular_inplace_vector<struct boxed, 5>;
            vector vec(std::from_range, std::views::iota(1, 4));
            vec.push_front(0);
            vec.insert(vec.begin() + 1, 9);
            vec.pop_back();
            vec.erase(vec.begin());
            vec.rotate_left();
            vector copy = vec;
            vector moved = std::move(copy);
            vector other(1, 7);
            swap(moved, other);
            copy = other;
            moved.assign(2, 5);
            moved.resize(1, 6);
            moved.prepend_range(std::views::iota(3, 5));
            erase(moved, 4);
            return copy.size() == 3 && *copy[0].value == 1 &&
                   *copy[1].value == 2 && *copy[2].value == 9 &&
                   moved.size() == 2 && *moved[0].value == 3 &&
                   *moved[1].value == 5;
        }());

        SUCCEED();
    }

    TEST_F(constexpr_tests, zero_capacity) {
        static_assert([] {
            empty_vector vec;
            vec.clear();
            vec.resize(0);
            vec.append_range(std::views::empty<int>);
            vec.rotate_left();
            empty_vector other = vec;
            swap(vec, other);
            return vec == other && !vec.try_push_back(1) && vec.empty();
        }());

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, erase__removes_equal) {
        auto vec = starting_at<int_vector>(3, {1, 2, 1, 3, 1});

        EXPECT_EQ(erase(vec, 1), 3);
        EXPECT_THAT(vec, ElementsAre(2, 3));
        EXPECT_EQ(erase(vec, 1L), 0);
    }

    TEST_F(function_tests, erase_if__removes_matching) {
        auto vec = starting_at<int_vector>(3, {1, 2, 3, 4, 5});

        EXPECT_EQ(erase_if(vec, [](const int x) { return x % 2 == 0; }), 2);
        EXPECT_THAT(vec, ElementsAre(1, 3, 5));
    }
} // namespace containers::circular_inplace_vector_testing
