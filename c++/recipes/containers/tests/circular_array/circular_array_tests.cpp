// ISO C Includes
#include <cstddef>

// ISO C++ Includes
#include <algorithm>
#include <compare>
#include <concepts>
#include <functional>
#include <iterator>
#include <limits>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include <containers/circular_array.hpp>

namespace containers::circular_array_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::circular_array;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class layout_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class iterator_tests : public ::testing::Test {};

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_array = circular_array<std::int32_t, 5>;

        using empty_array = circular_array<std::int32_t, 0>;

        using string_array = circular_array<std::string, 3>;

        using move_only_array = circular_array<std::unique_ptr<
                                    std::int32_t>,
                                    2
                                >;

        // ── `struct less_only` Definition ───────────────────────────────────
        // Has `<` but not `<=>`, so it is ordered with `<`.
        struct less_only {
            // ── Fields ──────────────────────────────────────────────────────
            std::int32_t value;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator<(
                const less_only& lhs,
                const less_only& rhs
            ) noexcept -> bool {
                return lhs.value < rhs.value;
            }

            [[nodiscard]]
            friend constexpr auto operator==(
                const less_only& lhs,
                const less_only& rhs
            ) noexcept -> bool {
                return lhs.value == rhs.value;
            }
        };

        // ── `struct unordered` Definition ───────────────────────────────────
        // Has neither `==`, `<` nor `<=>`.
        struct unordered {
            // ── Fields ──────────────────────────────────────────────────────
            std::int32_t value;
        };

        // ── `struct no_default` Definition ──────────────────────────────────
        // Can only be made from an `std::int32_t`.
        struct no_default {
            // ── Fields ──────────────────────────────────────────────────────
            std::int32_t value;

            // ── Constructors ────────────────────────────────────────────────
            constexpr no_default(
                const std::int32_t value
            ) noexcept : value(value) {}
        };

        // ── `struct explicit_default` Definition ────────────────────────────
        // Can be default-constructed, but only explicitly, so it can't fill
        // elements left without a value.
        struct explicit_default {
            // ── Fields ──────────────────────────────────────────────────────
            std::int32_t value;

            // ── Constructors ────────────────────────────────────────────────
            explicit constexpr explicit_default() noexcept : value(0) {}

            constexpr explicit_default(
                const std::int32_t value
            ) noexcept : value(value) {}
        };

        // ── `struct tagged` Definition ──────────────────────────────────────
        // Sorts by `key` only, so `tag` shows whether a sort was stable.
        struct tagged {
            // ── Fields ──────────────────────────────────────────────────────
            std::int32_t key;

            [[maybe_unused]]
            char tag;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const tagged&,
                const tagged&
            ) noexcept -> bool = default;
        };

        // ── `struct throwing_move` Definition ───────────────────────────────
        // Its moves may throw, so swapping it may too.
        struct throwing_move {
            // ── Constructors ────────────────────────────────────────────────
            throwing_move() = default;

            throwing_move(const throwing_move&) = default;

            throwing_move(throwing_move&&) noexcept(false) {}

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(
                const throwing_move&
            ) -> throwing_move& = default;

            auto operator=(
                throwing_move&&
            ) noexcept(false) -> throwing_move& {
                return *this;
            }
        };

        // ── Constants ───────────────────────────────────────────────────────
        constexpr int_array values{0, 1, 2, 3, 4};

        // `values` rotated so that it starts at 2, which puts the last two
        // elements at the start of the buffer.
        constexpr int_array rotated = [] -> int_array {
            int_array result = values;
            result.rotate_left(2);
            return result;
        }();

        // ── Concepts ────────────────────────────────────────────────────────
        // Whether `arr.sort()` compiles.
        template<typename A>
        concept sortable_by_default = requires(A& arr) { arr.sort(); };

        // Whether `arr.sort(less, &T::value)` compiles.
        template<typename A>
        concept sortable_by_value = requires(A& arr) {
            arr.sort(std::ranges::less(), &A::value_type::value);
        };

        // ── Functions ───────────────────────────────────────────────────────
        template<std::ranges::input_range R>
        [[nodiscard]]
        auto to_vector(
            R&& range
        ) -> std::vector<std::ranges::range_value_t<R>> {
            return {std::ranges::begin(range), std::ranges::end(range)};
        }
    } // namespace

    // ── Type Alias Tests ────────────────────────────────────────────────────
    TEST_F(type_alias_tests, value_type__is_t) {
        static_assert(std::is_same_v<int_array::value_type, std::int32_t>);
        static_assert(std::is_same_v<string_array::value_type, std::string>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, size_type__is_size_t) {
        static_assert(std::is_same_v<int_array::size_type, std::size_t>);

        SUCCEED();
    }

    TEST_F(type_alias_tests, difference_type__is_ptrdiff_t) {
        static_assert(
            std::is_same_v<int_array::difference_type, std::ptrdiff_t>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, pointer__is_value_pointer) {
        static_assert(
            std::is_same_v<int_array::pointer, std::int32_t*>
        );
        static_assert(
            std::is_same_v<int_array::const_pointer, const std::int32_t*>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reference__is_value_reference) {
        static_assert(std::is_same_v<int_array::reference, std::int32_t&>);
        static_assert(
            std::is_same_v<int_array::const_reference, const std::int32_t&>
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, iterator__references) {
        static_assert(
            std::is_same_v<
                std::iter_reference_t<int_array::iterator>,
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                std::iter_reference_t<int_array::const_iterator>,
                const std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                std::iter_value_t<int_array::const_iterator>,
                std::int32_t
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reverse_iterator__reverses_iterator) {
        static_assert(
            std::is_same_v<
                int_array::reverse_iterator,
                std::reverse_iterator<int_array::iterator>
            >
        );
        static_assert(
            std::is_same_v<
                int_array::const_reverse_iterator,
                std::reverse_iterator<int_array::const_iterator>
            >
        );

        SUCCEED();
    }

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, size__is_buffer_and_offset) {
        static_assert(
            sizeof(circular_array<std::size_t, 4>) ==
            sizeof(std::size_t[4]) + sizeof(std::size_t)
        );
        static_assert(sizeof(empty_array) == sizeof(std::size_t));

        SUCCEED();
    }

    TEST_F(layout_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<int_array>);
        static_assert(std::is_trivially_copyable_v<empty_array>);
        static_assert(!std::is_trivially_copyable_v<string_array>);

        SUCCEED();
    }

    TEST_F(layout_tests, is_random_access_range) {
        static_assert(std::ranges::random_access_range<int_array>);
        static_assert(std::ranges::random_access_range<const int_array>);
        static_assert(std::ranges::sized_range<int_array>);
        static_assert(std::ranges::common_range<int_array>);
        static_assert(std::ranges::random_access_range<empty_array>);

        SUCCEED();
    }

    TEST_F(layout_tests, is_not_contiguous_range) {
        static_assert(!std::ranges::contiguous_range<int_array>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<int_array>);
        static_assert(std::is_nothrow_default_constructible_v<string_array>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_not_constructible) {
        static_assert(
            !std::is_default_constructible_v<
                circular_array<struct no_default, 2>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__default_constructs) {
        const string_array arr;

        EXPECT_TRUE(std::ranges::all_of(arr, &std::string::empty));
    }

    TEST_F(constructor_tests, default_constructor__zeroes_elements) {
        constexpr int_array arr;
        constexpr int_array braced{};

        static_assert(
            std::ranges::all_of(
                arr, [](const std::int32_t x) -> bool { return x == 0; }
            )
        );
        static_assert(braced == arr);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__explicit_default) {
        constexpr circular_array<explicit_default, 2> arr;

        EXPECT_EQ(arr[0].value, 0);
        EXPECT_EQ(arr[1].value, 0);
    }

    TEST_F(constructor_tests, value_constructor__initializes_all) {
        static_assert(values[0] == 0);
        static_assert(values[2] == 2);
        static_assert(values[4] == 4);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__value_initializes_rest) {
        constexpr int_array arr{7, 8};

        static_assert(arr[0] == 7);
        static_assert(arr[1] == 8);
        static_assert(arr[2] == 0);
        static_assert(arr[4] == 0);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__copy_list_initialization) {
        const string_array arr = {"a", "b"};

        EXPECT_THAT(arr, ::testing::ElementsAre("a", "b", ""));
    }

    TEST_F(constructor_tests, value_constructor__rejects_too_many) {
        static_assert(
            !std::is_constructible_v<
                circular_array<std::int32_t, 2>,
                std::int32_t,
                std::int32_t,
                std::int32_t
            >
        );
        static_assert(!std::is_constructible_v<empty_array, std::int32_t>);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__rejects_narrowing) {
        static_assert(
            !std::is_constructible_v<circular_array<std::int32_t, 2>, double>
        );
        static_assert(
            !std::is_constructible_v<circular_array<char, 2>, std::int32_t>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__rejects_wrong_type) {
        static_assert(!std::is_constructible_v<int_array, std::string>);
        static_assert(!std::is_constructible_v<string_array, std::int32_t>);

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__without_default) {
        constexpr circular_array<no_default, 2> arr{1, 2};

        static_assert(arr[0].value == 1);
        static_assert(arr[1].value == 2);
        static_assert(
            !std::is_constructible_v<
                circular_array<no_default, 2>,
                std::int32_t
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__explicit_default) {
        static_assert(
            std::is_constructible_v<
                circular_array<explicit_default, 2>,
                std::int32_t,
                std::int32_t
            >
        );
        static_assert(
            !std::is_constructible_v<
                circular_array<explicit_default, 2>,
                std::int32_t
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, value_constructor__moves_rvalues) {
        auto value = std::make_unique<std::int32_t>(42);
        const std::int32_t* const address = value.get();

        const move_only_array arr{std::move(value)};

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(arr[0].get(), address);
        EXPECT_EQ(arr[1], nullptr);
    }

    TEST_F(constructor_tests, value_constructor__is_nothrow) {
        static_assert(
            std::is_nothrow_constructible_v<
                int_array,
                std::int32_t,
                std::int32_t
            >
        );
        static_assert(
            !std::is_nothrow_constructible_v<string_array, const char*>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, deduction_guide__deduces_type_and_size) {
        [[maybe_unused]]
        constexpr circular_array arr{1, 2, 3};

        static_assert(
            std::is_same_v<
                decltype(arr),
                const circular_array<std::int32_t, 3>
            >
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_trivial) {
        static_assert(std::is_trivially_copy_constructible_v<int_array>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__is_not_constructible) {
        static_assert(!std::is_copy_constructible_v<move_only_array>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor__keeps_rotation) {
        constexpr int_array copy = rotated;

        static_assert(copy == rotated);
        static_assert(copy[0] == 2);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__is_nothrow) {
        static_assert(std::is_nothrow_move_constructible_v<int_array>);
        static_assert(std::is_nothrow_move_constructible_v<move_only_array>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor__moves) {
        auto value = std::make_unique<std::int32_t>(42);
        const std::int32_t* const address = value.get();
        move_only_array src_arr{std::move(value)};

        const move_only_array dst_arr = std::move(src_arr);

        EXPECT_EQ(src_arr[0], nullptr);
        EXPECT_EQ(dst_arr[0].get(), address);
    }

    TEST_F(constructor_tests, empty__is_constructible) {
        constexpr empty_array arr{};

        static_assert(arr.empty());
        static_assert(arr.size() == 0);
        static_assert(
            std::is_default_constructible_v<
                circular_array<no_default, 0>
            >
        );

        SUCCEED();
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<int_array>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_not_trivial) {
        static_assert(!std::is_trivially_destructible_v<string_array>);

        SUCCEED();
    }

    TEST_F(destructor_tests, destroys_elements) {
        const auto value = std::make_shared<std::int32_t>(42);

        {
            const circular_array<
                std::shared_ptr<std::int32_t>,
                3
            > arr{value, value};

            EXPECT_EQ(value.use_count(), 3);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<int_array>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__keeps_rotation) {
        int_array arr = values;

        arr = rotated;

        EXPECT_EQ(arr, rotated);
        EXPECT_EQ(arr[0], 2);
    }

    TEST_F(operator_tests, move_assignment__moves) {
        auto value = std::make_unique<std::int32_t>(42);
        const std::int32_t* const address = value.get();
        move_only_array src_arr{std::move(value)};
        move_only_array dst_arr;

        dst_arr = std::move(src_arr);

        EXPECT_EQ(src_arr[0], nullptr);
        EXPECT_EQ(dst_arr[0].get(), address);
    }

    TEST_F(operator_tests, subscript__returns_element) {
        int_array arr = values;

        arr[2] = 9;

        EXPECT_EQ(arr[2], 9);
        EXPECT_EQ(&arr[2], &arr.at(2));
    }

    TEST_F(operator_tests, subscript__wraps) {
        static_assert(values[5] == 0);
        static_assert(values[7] == 2);
        static_assert(values[(5 * 1000) + 3] == 3);
        static_assert(values[std::numeric_limits<std::size_t>::max()] ==
                      values[std::numeric_limits<std::size_t>::max() % 5]);

        SUCCEED();
    }

    TEST_F(operator_tests, subscript__follows_rotation) {
        static_assert(rotated[0] == 2);
        static_assert(rotated[2] == 4);
        static_assert(rotated[3] == 0);
        static_assert(rotated[4] == 1);
        static_assert(rotated[6] == 3);

        SUCCEED();
    }

    TEST_F(operator_tests, subscript__const_returns_const_reference) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>()[0]),
                const std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>()[0]),
                std::int32_t&
            >
        );

        SUCCEED();
    }

    TEST_F(operator_tests, equality__true_cases) {
        static_assert(values == int_array{0, 1, 2, 3, 4});
        static_assert(rotated == int_array{2, 3, 4, 0, 1});
        static_assert(empty_array() == empty_array());

        SUCCEED();
    }

    TEST_F(operator_tests, equality__ignores_where_buffer_starts) {
        // The same elements in the same order, starting at different slots.
        constexpr int_array other = [] -> int_array {
            int_array result{4, 0, 1, 2, 3};
            result.rotate_left();
            return result;
        }();

        static_assert(other == values);

        SUCCEED();
    }

    TEST_F(operator_tests, equality__false_cases) {
        static_assert(values != rotated);
        static_assert(values != int_array{0, 1, 2, 3, 5});

        SUCCEED();
    }

    TEST_F(operator_tests, equality__not_comparable) {
        static_assert(
            !std::equality_comparable<circular_array<unordered, 2>>
        );

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__strong_ordering) {
        static_assert(
            std::is_same_v<
                decltype(values <=> values),
                std::strong_ordering
            >
        );
        static_assert((values <=> rotated) < 0);
        static_assert((rotated <=> values) > 0);
        static_assert((rotated <=> int_array{2, 3, 4, 0, 1}) == 0);

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__weak_ordering) {
        using less_array = circular_array<less_only, 2>;
        constexpr less_array lhs{1, 2};
        constexpr less_array rhs{1, 3};

        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        static_assert((lhs <=> rhs) == std::weak_ordering::less);
        static_assert((lhs <=> lhs) == std::weak_ordering::equivalent);

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__partial_ordering) {
        constexpr double nan = std::numeric_limits<double>::quiet_NaN();
        constexpr circular_array lhs{1.0, nan};
        constexpr circular_array rhs{1.0, 2.0};

        EXPECT_EQ(lhs <=> rhs, std::partial_ordering::unordered);
    }

    TEST_F(operator_tests, three_way__not_comparable) {
        static_assert(
            !std::three_way_comparable<circular_array<unordered, 2>>
        );

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, unchecked_at__follows_rotation) {
        int_array arr = rotated;

        for (std::size_t i = 0; i < arr.size(); ++i) {
            EXPECT_EQ(arr.unchecked_at(i), rotated[i]) << "at " << i;
            EXPECT_EQ(&arr.unchecked_at(i), &arr[i]) << "at " << i;
            EXPECT_EQ(
                &std::as_const(arr).unchecked_at(i),
                &arr[i]
            ) << "at " << i;
        }

        arr.unchecked_at(1) = 7;

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(2, 7, 4, 0, 1));
    }

    TEST_F(method_tests, unchecked_at__wraps) {
        int_array arr = rotated;

        EXPECT_EQ(&arr.unchecked_at(5), &arr.front());
        EXPECT_EQ(&arr.unchecked_at(13), &arr[3]);
        EXPECT_EQ(&std::as_const(arr).unchecked_at(9), &arr.back());
    }

    TEST_F(method_tests, unchecked_at__return_types) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().unchecked_at(0)),
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().unchecked_at(0)),
                const std::int32_t&
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_at__is_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().unchecked_at(0)));
        static_assert(
            noexcept(std::declval<const int_array&>().unchecked_at(0))
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_at__is_constexpr) {
        static_assert(rotated.unchecked_at(0) == 2);
        static_assert(rotated.unchecked_at(4) == 1);
        static_assert(rotated.unchecked_at(5) == 2);

        constexpr int_array arr = [] -> int_array {
            int_array result = rotated;
            result.unchecked_at(2) = 9;
            return result;
        }();

        static_assert(arr == int_array{2, 3, 9, 0, 1});

        SUCCEED();
    }

    TEST_F(method_tests, try_at__follows_rotation) {
        int_array arr = rotated;

        for (std::size_t i = 0; i < arr.size(); ++i) {
            const auto element = arr.try_at(i);
            const auto const_element = std::as_const(arr).try_at(i);

            ASSERT_TRUE(element.has_value()) << "at " << i;
            ASSERT_TRUE(const_element.has_value()) << "at " << i;
            EXPECT_EQ(element->get(), rotated[i]) << "at " << i;
            EXPECT_EQ(&element->get(), &arr[i]) << "at " << i;
            EXPECT_EQ(&const_element->get(), &arr[i]) << "at " << i;
        }
    }

    TEST_F(method_tests, try_at__writes_through) {
        string_array arr{"a", "b", "c"};
        arr.rotate_left();

        const auto element = arr.try_at(1);
        ASSERT_TRUE(element.has_value());
        element->get() = "z";

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre("b", "z", "a"));
    }

    // The reference names the element's slot, not its position.
    TEST_F(method_tests, try_at__keeps_element_after_rotation) {
        int_array arr = values;

        const auto element = arr.try_at(1);
        arr.rotate_left();

        ASSERT_TRUE(element.has_value());
        EXPECT_EQ(element->get(), 1);
        EXPECT_EQ(&element->get(), &arr[0]);
    }

    TEST_F(method_tests, try_at__does_not_copy) {
        move_only_array arr{
            std::make_unique<std::int32_t>(1),
            std::make_unique<std::int32_t>(2)
        };

        const auto element = arr.try_at(1);

        ASSERT_TRUE(element.has_value());
        EXPECT_EQ(&element->get(), &arr[1]);
        EXPECT_EQ(*element->get(), 2);
    }

    TEST_F(method_tests, try_at__wraps) {
        int_array arr = rotated;
        const int_array& const_arr = arr;

        const auto element = arr.try_at(5);
        const auto const_element = const_arr.try_at(9);

        ASSERT_TRUE(element.has_value());
        ASSERT_TRUE(const_element.has_value());
        EXPECT_EQ(&element->get(), &arr[0]);
        EXPECT_EQ(&const_element->get(), &arr[4]);
    }

    TEST_F(method_tests, try_at__empty_is_nullopt) {
        empty_array arr;

        EXPECT_FALSE(arr.try_at(0).has_value());
        EXPECT_FALSE(std::as_const(arr).try_at(0).has_value());
    }

    TEST_F(method_tests, try_at__return_types) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().try_at(0)),
                std::optional<std::reference_wrapper<std::int32_t>>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().try_at(0)),
                std::optional<std::reference_wrapper<const std::int32_t>>
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, try_at__is_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().try_at(0)));
        static_assert(
            noexcept(std::declval<const int_array&>().try_at(0))
        );

        SUCCEED();
    }

    TEST_F(method_tests, try_at__is_constexpr) {
        static_assert(rotated.try_at(2)->get() == 4);
        static_assert(rotated.try_at(5)->get() == 2);

        SUCCEED();
    }

    TEST_F(method_tests, at__returns_element) {
        int_array arr = rotated;

        EXPECT_EQ(arr.at(0), 2);
        EXPECT_EQ(arr.at(4), 1);
        EXPECT_EQ(&arr.at(3), &arr[3]);

        arr.at(1) = 7;

        EXPECT_EQ(arr[1], 7);
        EXPECT_EQ(std::as_const(arr).at(1), 7);
    }

    TEST_F(method_tests, at__wraps) {
        int_array arr = rotated;
        const int_array& const_arr = arr;

        EXPECT_EQ(&arr.at(5), &arr[0]);
        EXPECT_EQ(&arr.at(13), &arr[3]);
        EXPECT_EQ(&const_arr.at(9), &arr[4]);
    }

    TEST_F(method_tests, front_back__follow_rotation) {
        static_assert(values.front() == 0);
        static_assert(values.back() == 4);
        static_assert(rotated.front() == 2);
        static_assert(rotated.back() == 1);

        int_array arr = rotated;
        arr.front() = 8;
        arr.back() = 9;

        EXPECT_EQ(arr[0], 8);
        EXPECT_EQ(arr[4], 9);
    }

    // Checks every rotation, because a start that is counted twice still
    // gives the right element when the array isn't rotated.
    TEST_F(method_tests, front_back__every_rotation) {
        for (std::size_t k = 0; k < values.size(); ++k) {
            int_array arr = values;
            arr.rotate_left(k);
            const int_array& const_arr = arr;

            EXPECT_EQ(&arr.front(), &arr[0]) << "rotated by " << k;
            EXPECT_EQ(&const_arr.front(), &arr[0]) << "rotated by " << k;
            EXPECT_EQ(&arr.back(), &arr[4]) << "rotated by " << k;
            EXPECT_EQ(&const_arr.back(), &arr[4]) << "rotated by " << k;
        }
    }

    TEST_F(method_tests, unchecked_front_back__every_rotation) {
        for (std::size_t k = 0; k < values.size(); ++k) {
            int_array arr = values;
            arr.rotate_left(k);
            const int_array& const_arr = arr;

            EXPECT_EQ(&arr.unchecked_front(), &arr[0]) << "rotated by " << k;
            EXPECT_EQ(
                &const_arr.unchecked_front(),
                &arr[0]
            ) << "rotated by " << k;
            EXPECT_EQ(&arr.unchecked_back(), &arr[4]) << "rotated by " << k;
            EXPECT_EQ(
                &const_arr.unchecked_back(),
                &arr[4]
            ) << "rotated by " << k;
        }
    }

    TEST_F(method_tests, unchecked_front_back__write_through) {
        int_array arr = rotated;
        arr.unchecked_front() = 8;
        arr.unchecked_back() = 9;

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(8, 3, 4, 0, 9));
    }

    TEST_F(method_tests, unchecked_front_back__return_types) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().unchecked_front()),
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().unchecked_front()),
                const std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().unchecked_back()),
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().unchecked_back()),
                const std::int32_t&
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_front_back__are_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().unchecked_front()));
        static_assert(
            noexcept(std::declval<const int_array&>().unchecked_front())
        );
        static_assert(noexcept(std::declval<int_array&>().unchecked_back()));
        static_assert(
            noexcept(std::declval<const int_array&>().unchecked_back())
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_front_back__are_constexpr) {
        static_assert(rotated.unchecked_front() == 2);
        static_assert(rotated.unchecked_back() == 1);

        SUCCEED();
    }

    TEST_F(method_tests, try_front_back__every_rotation) {
        for (std::size_t k = 0; k < values.size(); ++k) {
            int_array arr = values;
            arr.rotate_left(k);
            const int_array& const_arr = arr;

            const auto front = arr.try_front();
            const auto const_front = const_arr.try_front();
            const auto back = arr.try_back();
            const auto const_back = const_arr.try_back();

            ASSERT_TRUE(front.has_value()) << "rotated by " << k;
            ASSERT_TRUE(const_front.has_value()) << "rotated by " << k;
            ASSERT_TRUE(back.has_value()) << "rotated by " << k;
            ASSERT_TRUE(const_back.has_value()) << "rotated by " << k;
            EXPECT_EQ(&front->get(), &arr[0]) << "rotated by " << k;
            EXPECT_EQ(&const_front->get(), &arr[0]) << "rotated by " << k;
            EXPECT_EQ(&back->get(), &arr[4]) << "rotated by " << k;
            EXPECT_EQ(&const_back->get(), &arr[4]) << "rotated by " << k;
        }
    }

    TEST_F(method_tests, try_front_back__write_through) {
        string_array arr{"a", "b", "c"};
        arr.rotate_left();

        const auto front = arr.try_front();
        const auto back = arr.try_back();
        ASSERT_TRUE(front.has_value());
        ASSERT_TRUE(back.has_value());
        front->get() = "y";
        back->get() = "z";

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre("y", "c", "z"));
    }

    TEST_F(method_tests, try_front_back__empty_is_nullopt) {
        empty_array arr;
        const empty_array& const_arr = arr;

        EXPECT_FALSE(arr.try_front().has_value());
        EXPECT_FALSE(const_arr.try_front().has_value());
        EXPECT_FALSE(arr.try_back().has_value());
        EXPECT_FALSE(const_arr.try_back().has_value());
    }

    TEST_F(method_tests, try_front_back__return_types) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().try_front()),
                std::optional<std::reference_wrapper<std::int32_t>>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().try_front()),
                std::optional<std::reference_wrapper<const std::int32_t>>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().try_back()),
                std::optional<std::reference_wrapper<std::int32_t>>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().try_back()),
                std::optional<std::reference_wrapper<const std::int32_t>>
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, try_front_back__are_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().try_front()));
        static_assert(noexcept(std::declval<const int_array&>().try_front()));
        static_assert(noexcept(std::declval<int_array&>().try_back()));
        static_assert(noexcept(std::declval<const int_array&>().try_back()));

        SUCCEED();
    }

    TEST_F(method_tests, try_front_back__are_constexpr) {
        static_assert(rotated.try_front()->get() == 2);
        static_assert(rotated.try_back()->get() == 1);
        static_assert(!empty_array().try_front().has_value());
        static_assert(!empty_array().try_back().has_value());

        SUCCEED();
    }

    TEST_F(method_tests, at_front_back__empty_throws) {
        empty_array arr;
        const empty_array& const_arr = arr;

        EXPECT_THROW(static_cast<void>(arr.at(0)), std::out_of_range);
        EXPECT_THROW(static_cast<void>(const_arr.at(0)), std::out_of_range);
        EXPECT_THROW(static_cast<void>(arr.front()), std::out_of_range);
        EXPECT_THROW(static_cast<void>(const_arr.front()), std::out_of_range);
        EXPECT_THROW(static_cast<void>(arr.back()), std::out_of_range);
        EXPECT_THROW(static_cast<void>(const_arr.back()), std::out_of_range);
    }

    #ifndef NDEBUG
        TEST_F(method_tests, unchecked_access__asserts_not_empty) {
            empty_array arr;
            const empty_array& const_arr = arr;

            EXPECT_DEATH(
                static_cast<void>(arr.unchecked_at(0)),
                "circular_array is empty"
            );
            EXPECT_DEATH(
                static_cast<void>(const_arr.unchecked_at(0)),
                "circular_array is empty"
            );
            EXPECT_DEATH(
                static_cast<void>(arr.unchecked_front()),
                "circular_array is empty"
            );
            EXPECT_DEATH(
                static_cast<void>(const_arr.unchecked_front()),
                "circular_array is empty"
            );
            EXPECT_DEATH(
                static_cast<void>(arr.unchecked_back()),
                "circular_array is empty"
            );
            EXPECT_DEATH(
                static_cast<void>(const_arr.unchecked_back()),
                "circular_array is empty"
            );
        }
    #endif

    TEST_F(method_tests, begin_end__walk_in_order) {
        EXPECT_THAT(to_vector(values), ::testing::ElementsAre(0, 1, 2, 3, 4));
        EXPECT_THAT(to_vector(rotated), ::testing::ElementsAre(2, 3, 4, 0, 1));
    }

    TEST_F(method_tests, begin_end__const_iterators) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().begin()),
                int_array::const_iterator
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().cbegin()),
                int_array::const_iterator
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, begin_end__empty) {
        empty_array arr;

        EXPECT_EQ(arr.begin(), arr.end());
        EXPECT_EQ(arr.rbegin(), arr.rend());
        EXPECT_EQ(std::ranges::distance(arr), 0);
    }

    TEST_F(method_tests, rbegin_rend__reverse) {
        int_array arr = rotated;

        EXPECT_THAT(
            std::vector(arr.rbegin(), arr.rend()),
            ::testing::ElementsAre(1, 0, 4, 3, 2)
        );
        EXPECT_THAT(
            std::vector(arr.crbegin(), arr.crend()),
            ::testing::ElementsAre(1, 0, 4, 3, 2)
        );

        *arr.rbegin() = 7;

        EXPECT_EQ(arr[4], 7);
    }

    TEST_F(method_tests, empty_size_max_size__are_static) {
        static_assert(!int_array::empty());
        static_assert(empty_array::empty());
        static_assert(int_array::size() == 5);
        static_assert(int_array::max_size() == 5);
        static_assert(std::ranges::size(values) == 5);

        SUCCEED();
    }

    TEST_F(method_tests, rotate_left__by_one) {
        int_array arr = values;

        arr.rotate_left();

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(1, 2, 3, 4, 0));
    }

    TEST_F(method_tests, rotate_left__by_k) {
        static_assert(rotated == int_array{2, 3, 4, 0, 1});

        int_array arr = rotated;
        arr.rotate_left(4);

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(1, 2, 3, 4, 0));
    }

    TEST_F(method_tests, rotate_left__wraps) {
        int_array arr = values;

        arr.rotate_left(5);

        EXPECT_EQ(arr, values);

        arr.rotate_left(12);

        EXPECT_EQ(arr, (int_array{2, 3, 4, 0, 1}));

        arr.rotate_left(std::numeric_limits<std::size_t>::max());
        arr.rotate_right(std::numeric_limits<std::size_t>::max());

        EXPECT_EQ(arr, (int_array{2, 3, 4, 0, 1}));
    }

    TEST_F(method_tests, rotate_left__does_not_move_elements) {
        int_array arr = values;
        const std::int32_t* const address = &arr[3];

        arr.rotate_left(2);

        EXPECT_EQ(&arr[1], address);
    }

    TEST_F(method_tests, rotate_right__by_one) {
        int_array arr = values;

        arr.rotate_right();

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(4, 0, 1, 2, 3));
    }

    TEST_F(method_tests, rotate_right__undoes_rotate_left) {
        int_array arr = values;

        for (std::size_t k = 0; k < 12; ++k) {
            arr.rotate_left(k);
            arr.rotate_right(k);

            EXPECT_EQ(arr, values) << "k = " << k;
        }
    }

    TEST_F(method_tests, rotate__is_noexcept) {
        static_assert(noexcept(std::declval<string_array&>().rotate_left()));
        static_assert(noexcept(std::declval<string_array&>().rotate_right()));

        SUCCEED();
    }

    TEST_F(method_tests, rotate__empty_does_nothing) {
        empty_array arr;

        arr.rotate_left(3);
        arr.rotate_right(3);

        EXPECT_EQ(arr.begin(), arr.end());
    }

    TEST_F(method_tests, push_back__keeps_latest) {
        circular_array<std::int32_t, 3> arr{};

        for (std::int32_t i = 1; i <= 7; ++i) {
            arr.push_back(i);
        }

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(5, 6, 7));
    }

    TEST_F(method_tests, push_back__moves) {
        move_only_array arr{
            std::make_unique<std::int32_t>(1),
            std::make_unique<std::int32_t>(2)
        };
        auto value = std::make_unique<std::int32_t>(3);

        arr.push_back(std::move(value));

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(*arr[0], 2);
        EXPECT_EQ(*arr[1], 3);
    }

    TEST_F(method_tests, push_back__copies) {
        string_array arr{"a", "b", "c"};
        const std::string value = "d";

        arr.push_back(value);

        EXPECT_EQ(value, "d");
        EXPECT_THAT(arr, ::testing::ElementsAre("b", "c", "d"));
    }

    TEST_F(method_tests, push_front__keeps_latest) {
        circular_array<std::int32_t, 3> arr{};

        for (std::int32_t i = 1; i <= 7; ++i) {
            arr.push_front(i);
        }

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(7, 6, 5));
    }

    TEST_F(method_tests, make_contiguous__returns_elements_in_order) {
        int_array arr = rotated;

        const std::span<std::int32_t, 5> elements = arr.make_contiguous();

        EXPECT_THAT(elements, ::testing::ElementsAre(2, 3, 4, 0, 1));
        EXPECT_EQ(arr, rotated);
        EXPECT_EQ(elements.data(), &arr.front());
        EXPECT_EQ(&elements[4], &arr.back());
    }

    TEST_F(method_tests, make_contiguous__keeps_rotating) {
        int_array arr = rotated;
        static_cast<void>(arr.make_contiguous());

        arr.rotate_right(2);

        EXPECT_EQ(arr, values);
    }

    TEST_F(method_tests, make_contiguous__empty) {
        empty_array arr;

        EXPECT_TRUE(arr.make_contiguous().empty());
    }

    TEST_F(method_tests, fill__sets_every_element) {
        string_array arr{"a", "b", "c"};
        arr.rotate_left();

        arr.fill("z");

        EXPECT_THAT(arr, ::testing::Each("z"));
    }

    TEST_F(method_tests, swap__exchanges_elements_and_rotation) {
        int_array lhs = values;
        int_array rhs = rotated;

        lhs.swap(rhs);

        EXPECT_EQ(lhs, rotated);
        EXPECT_EQ(rhs, values);
    }

    TEST_F(method_tests, swap__free_function) {
        move_only_array lhs{std::make_unique<std::int32_t>(1)};
        move_only_array rhs{std::make_unique<std::int32_t>(2)};
        rhs.rotate_left();

        using std::swap;
        swap(lhs, rhs);

        EXPECT_EQ(lhs[0], nullptr);
        EXPECT_EQ(*lhs[1], 2);
        EXPECT_EQ(*rhs[0], 1);
    }

    TEST_F(method_tests, swap__is_nothrow) {
        static_assert(std::is_nothrow_swappable_v<int_array>);
        static_assert(std::is_nothrow_swappable_v<move_only_array>);
        static_assert(
            std::is_nothrow_swappable_v<
                circular_array<struct throwing_move, 0>
            >
        );
        static_assert(
            !std::is_nothrow_swappable_v<
                circular_array<struct throwing_move, 2>
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, sort__sorts_rotated) {
        constexpr int_array sorted = [] {
            int_array result{3, 0, 4, 1, 2};
            result.rotate_left(3);
            result.sort();
            return result;
        }();

        static_assert(sorted == values);

        SUCCEED();
    }

    TEST_F(method_tests, sort__with_comparator) {
        int_array arr = rotated;

        arr.sort(std::ranges::greater());

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(4, 3, 2, 1, 0));
    }

    TEST_F(method_tests, sort__with_projection) {
        string_array arr{"ccc", "a", "bb"};
        arr.rotate_right();

        arr.sort(std::ranges::less(), &std::string::size);

        EXPECT_THAT(arr, ::testing::ElementsAre("a", "bb", "ccc"));
    }

    TEST_F(method_tests, sort__move_only) {
        move_only_array arr{
            std::make_unique<std::int32_t>(2),
            std::make_unique<std::int32_t>(1)
        };

        arr.sort(
            std::ranges::less(),
            [](const std::unique_ptr<std::int32_t>& p
        ) -> std::int32_t { return *p; });

        EXPECT_EQ(*arr[0], 1);
        EXPECT_EQ(*arr[1], 2);
    }

    TEST_F(method_tests, sort__keeps_rotating) {
        int_array arr = rotated;

        arr.sort();
        arr.rotate_left(3);

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(3, 4, 0, 1, 2));
    }

    TEST_F(method_tests, sort__requires_sortable) {
        static_assert(
            !sortable_by_default<circular_array<unordered, 2>>
        );
        static_assert(sortable_by_value<circular_array<unordered, 2>>);

        SUCCEED();
    }

    TEST_F(method_tests, stable_sort__keeps_equal_elements_in_order) {
        // Logical order a, b, c, d, e, f, but the buffer starts at d, so a
        // sort that ignored the rotation would put d before a.
        circular_array arr{
            tagged{.key=1, .tag='d'},
            tagged{.key=0, .tag='e'},
            tagged{.key=1, .tag='f'},
            tagged{.key=1, .tag='a'},
            tagged{.key=0, .tag='b'},
            tagged{.key=0, .tag='c'}
        };
        arr.rotate_left(3);

        arr.stable_sort(std::ranges::less(), &tagged::key);

        EXPECT_THAT(
            arr,
            ::testing::ElementsAre(
                tagged{.key = 0, .tag = 'b'},
                tagged{.key = 0, .tag = 'c'},
                tagged{.key = 0, .tag = 'e'},
                tagged{.key = 1, .tag = 'a'},
                tagged{.key = 1, .tag = 'd'},
                tagged{.key = 1, .tag = 'f'}
            )
        );
    }

    TEST_F(method_tests, stable_sort__with_comparator) {
        int_array arr = rotated;

        arr.stable_sort(std::ranges::greater());

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(4, 3, 2, 1, 0));
    }

    // ── Iterator Tests ──────────────────────────────────────────────────────
    TEST_F(iterator_tests, is_random_access_iterator) {
        static_assert(std::random_access_iterator<int_array::iterator>);
        static_assert(std::random_access_iterator<int_array::const_iterator>);
        static_assert(
            std::sized_sentinel_for<int_array::iterator, int_array::iterator>
        );

        SUCCEED();
    }

    TEST_F(iterator_tests, is_not_contiguous_iterator) {
        static_assert(!std::contiguous_iterator<int_array::iterator>);

        SUCCEED();
    }

    TEST_F(iterator_tests, is_writable_unless_const) {
        static_assert(
            std::indirectly_writable<int_array::iterator, std::int32_t>
        );
        static_assert(
            !std::indirectly_writable<int_array::const_iterator, std::int32_t>
        );

        SUCCEED();
    }

    TEST_F(iterator_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<int_array::iterator>);

        SUCCEED();
    }

    TEST_F(iterator_tests, default_iterators__compare_equal) {
        static_assert(int_array::iterator() == int_array::iterator());

        SUCCEED();
    }

    TEST_F(iterator_tests, converts_to_const_iterator) {
        static_assert(
            std::is_nothrow_convertible_v<
                int_array::iterator,
                int_array::const_iterator
            >
        );
        static_assert(
            !std::is_convertible_v<
                int_array::const_iterator,
                int_array::iterator
            >
        );

        int_array arr = rotated;
        const int_array::const_iterator it = arr.begin() + 2;

        EXPECT_EQ(*it, 4);
    }

    TEST_F(iterator_tests, compares_with_const_iterator) {
        int_array arr = values;

        EXPECT_TRUE(arr.begin() == arr.cbegin());
        EXPECT_TRUE(arr.cbegin() == arr.begin());
        EXPECT_TRUE(arr.begin() < arr.cend());
        EXPECT_EQ(arr.cend() - arr.begin(), 5);
    }

    TEST_F(iterator_tests, arithmetic) {
        int_array arr = rotated;
        auto it = arr.begin();

        EXPECT_EQ(*(it + 3), 0);
        EXPECT_EQ(*(3 + it), 0);
        EXPECT_EQ(it[4], 1);

        it += 4;

        EXPECT_EQ(*it, 1);
        EXPECT_EQ(*(it - 1), 0);
        EXPECT_EQ(it - arr.begin(), 4);

        it -= 2;

        EXPECT_EQ(*it, 4);
        EXPECT_EQ(arr.end() - arr.begin(), 5);
    }

    TEST_F(iterator_tests, increment_decrement) {
        int_array arr = rotated;
        auto it = arr.begin();

        EXPECT_EQ(*it++, 2);
        EXPECT_EQ(*it, 3);
        EXPECT_EQ(*++it, 4);
        EXPECT_EQ(*it--, 4);
        EXPECT_EQ(*--it, 2);
        EXPECT_EQ(&++it, &it);
    }

    TEST_F(iterator_tests, ordering) {
        int_array arr = values;

        EXPECT_TRUE(arr.begin() < arr.begin() + 1);
        EXPECT_TRUE(arr.end() > arr.begin());
        EXPECT_EQ(arr.begin() <=> arr.begin(), std::strong_ordering::equal);
    }

    TEST_F(iterator_tests, wraps_across_buffer_end) {
        int_array arr = rotated;

        // Element 2 is in the buffer's last slot, element 3 in its first.
        EXPECT_EQ(&arr.begin()[3], &arr.begin()[2] - 4);
        EXPECT_EQ(arr.begin().operator->(), &arr[0]);
    }

    TEST_F(iterator_tests, standard_algorithms) {
        int_array arr = rotated;

        std::ranges::reverse(arr);

        EXPECT_THAT(to_vector(arr), ::testing::ElementsAre(1, 0, 4, 3, 2));
        EXPECT_EQ(*std::ranges::find(arr, 4), 4);
        EXPECT_EQ(std::ranges::find(arr, 4) - arr.begin(), 2);

        std::ranges::sort(arr);

        EXPECT_TRUE(std::ranges::binary_search(arr, 3));
        EXPECT_EQ(*std::ranges::lower_bound(arr, 2), 2);
    }
} // namespace containers::circular_array_testing
