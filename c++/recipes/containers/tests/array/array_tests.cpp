// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <array>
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
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

// Google Test Includes
#include <gtest/gtest.h>
#include <gmock/gmock.h>

// Local Includes
#include <containers/array.hpp>

namespace containers::array_testing {
    // ── Using Declarations ──────────────────────────────────────────────────
    using containers::array;

    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class type_alias_tests : public ::testing::Test {};

        class layout_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class function_tests : public ::testing::Test {};

        // ── Type Aliases ────────────────────────────────────────────────────
        using int_array = array<std::int32_t, 4>;

        using empty_array = array<std::int32_t, 0>;

        using string_array = array<std::string, 3>;

        using move_only_array = array<std::unique_ptr<std::int32_t>, 2>;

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
            [[maybe_unused]]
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

        // ── `struct throwing_move` Definition ───────────────────────────────
        // Its moves may throw, so swapping it may too.
        struct throwing_move {
            // ── Constructors ────────────────────────────────────────────────
            throwing_move() = default;

            throwing_move(const throwing_move&) = default;

            throwing_move(throwing_move&&) noexcept(false) {}

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const throwing_move&) -> throwing_move& = default;

            auto operator=(throwing_move&&) noexcept(false) -> throwing_move& {
                return *this;
            }
        };

        // ── `struct point` Definition ───────────────────────────────────────
        // An aggregate, for initializing nested aggregates.
        struct point {
            // ── Fields ──────────────────────────────────────────────────────
            std::int32_t x;

            std::int32_t y;

            // ── Operators ───────────────────────────────────────────────────
            [[nodiscard]]
            friend constexpr auto operator==(
                const point&,
                const point&
            ) noexcept -> bool = default;
        };

        // ── `struct copy_deleted` Definition ────────────────────────────────
        // Trivially copyable, but can be assigned and not copy-constructed.
        struct copy_deleted {
            // ── Fields ──────────────────────────────────────────────────────
            std::int32_t value = 0;

            // ── Constructors ────────────────────────────────────────────────
            copy_deleted() = default;

            copy_deleted(const copy_deleted&) = delete;

            // ── Operators ───────────────────────────────────────────────────
            auto operator=(const copy_deleted&) -> copy_deleted& = default;
        };

        // ── `struct holder` Definition ──────────────────────────────────────
        // Takes an array as a template argument, which only a structural
        // type allows.
        template<array<std::int32_t, 2> Values>
        struct holder {
            // ── Constants ───────────────────────────────────────────────────
            static constexpr std::int32_t sum = Values[0] + Values[1];
        };

        // ── Concepts ────────────────────────────────────────────────────────
        // Whether `T{args...}` is valid. `std::is_constructible` checks
        // `T(args...)` instead, which can't elide braces, so it can't tell
        // which aggregate initializations work.
        template<typename T, typename... Args>
        concept brace_constructible = requires(Args&&... args) {
            T{std::forward<Args>(args)...};
        };

        // Whether `array{args...}` can deduce the array's type and size.
        template<typename... Args>
        concept deducible = requires(Args&&... args) {
            array{std::forward<Args>(args)...};
        };

        // ── Constants ───────────────────────────────────────────────────────
        constexpr int_array values{3, 1, 4, 1};

        // ── Helpers ─────────────────────────────────────────────────────────
        // Checks `<=>` against `std::array` on arrays that differ at one
        // position, for every position, and with a later difference that points
        // the other way and must be ignored.
        template<typename T, std::size_t N>
        void expect_orders_like_std_array(const T low, const T high) {
            array<T, N> lhs{};
            array<T, N> rhs{};
            std::array<T, N> std_lhs{};
            std::array<T, N> std_rhs{};
            EXPECT_TRUE((lhs <=> rhs) == 0);

            for (std::size_t i = 0; i < N; ++i) {
                lhs[i] = std_lhs[i] = low;
                rhs[i] = std_rhs[i] = high;
                if (i + 1 < N) {
                    lhs[N - 1] = std_lhs[N - 1] = high;
                    rhs[N - 1] = std_rhs[N - 1] = low;
                }

                EXPECT_EQ(lhs <=> rhs, std_lhs <=> std_rhs) << "at " << i;
                EXPECT_EQ(rhs <=> lhs, std_rhs <=> std_lhs) << "at " << i;
                EXPECT_TRUE(lhs < rhs) << "at " << i;

                lhs[i] = rhs[i] = std_lhs[i] = std_rhs[i] = T{};
                lhs[N - 1] = rhs[N - 1] = T{};
                std_lhs[N - 1] = std_rhs[N - 1] = T{};
            }
        }

        // Sizes below, at and around multiples of a 64-byte block.
        template<typename T>
        void expect_orders_like_std_array(const T low, const T high) {
            constexpr std::size_t block_size = 64 / sizeof(T);
            expect_orders_like_std_array<T, 1>(low, high);
            expect_orders_like_std_array<T, block_size - 1>(low, high);
            expect_orders_like_std_array<T, block_size>(low, high);
            expect_orders_like_std_array<T, block_size + 1>(low, high);
            expect_orders_like_std_array<T, (3 * block_size) + 5>(low, high);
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
        static_assert(std::is_same_v<int_array::pointer, std::int32_t*>);
        static_assert(
            std::is_same_v<int_array::const_pointer,
            const std::int32_t*>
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

    TEST_F(type_alias_tests, iterator__is_contiguous) {
        static_assert(std::contiguous_iterator<int_array::iterator>);
        static_assert(std::contiguous_iterator<int_array::const_iterator>);
        static_assert(
            std::is_same_v<
                std::iter_reference_t<int_array::const_iterator>,
                const std::int32_t&
            >
        );

        SUCCEED();
    }

    TEST_F(type_alias_tests, reverse_iterator__reverses_iterator) {
        static_assert(
            std::is_same_v<
                int_array::reverse_iterator,
                std::reverse_iterator<std::int32_t*>
            >
        );
        static_assert(
            std::is_same_v<
                int_array::const_reverse_iterator,
                std::reverse_iterator<const std::int32_t*>
            >
        );

        SUCCEED();
    }

    // ── Layout Tests ────────────────────────────────────────────────────────
    TEST_F(layout_tests, size__matches_c_array) {
        static_assert(sizeof(int_array) == sizeof(std::int32_t[4]));
        static_assert(alignof(int_array) == alignof(std::int32_t[4]));
        static_assert(sizeof(string_array) == sizeof(std::string[3]));

        SUCCEED();
    }

    TEST_F(layout_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<int_array>);
        static_assert(std::is_trivially_copyable_v<empty_array>);
        static_assert(!std::is_trivially_copyable_v<string_array>);

        SUCCEED();
    }

    TEST_F(layout_tests, is_standard_layout) {
        static_assert(std::is_standard_layout_v<int_array>);

        SUCCEED();
    }

    TEST_F(layout_tests, is_aggregate) {
        static_assert(std::is_aggregate_v<int_array>);
        static_assert(std::is_aggregate_v<string_array>);
        static_assert(std::is_aggregate_v<empty_array>);

        SUCCEED();
    }

    TEST_F(layout_tests, is_structural) {
        static_assert(holder<array{20, 22}>::sum == 42);

        SUCCEED();
    }

    TEST_F(layout_tests, is_contiguous_range) {
        static_assert(std::ranges::contiguous_range<int_array>);
        static_assert(std::ranges::sized_range<int_array>);
        static_assert(std::ranges::contiguous_range<const int_array>);
        static_assert(std::ranges::contiguous_range<empty_array>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor__is_trivial) {
        static_assert(std::is_trivially_default_constructible_v<int_array>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_nothrow) {
        static_assert(std::is_nothrow_default_constructible_v<int_array>);
        static_assert(std::is_nothrow_default_constructible_v<string_array>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__is_not_constructible) {
        static_assert(
            !std::is_default_constructible_v<array<no_default, 2>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor__default_constructs) {
        const string_array arr;

        EXPECT_TRUE(std::ranges::all_of(arr, &std::string::empty));
    }

    TEST_F(constructor_tests, value_initialization__zeroes_elements) {
        constexpr int_array arr{};

        static_assert(
            std::ranges::all_of(
                arr,
                [](const std::int32_t x) -> bool { return x == 0; }
            )
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__initializes_all) {
        static_assert(values[0] == 3);
        static_assert(values[1] == 1);
        static_assert(values[2] == 4);
        static_assert(values[3] == 1);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__fills_rest) {
        constexpr int_array arr{7, 8};

        static_assert(arr[0] == 7);
        static_assert(arr[1] == 8);
        static_assert(arr[2] == 0);
        static_assert(arr[3] == 0);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__inner_braces) {
        constexpr int_array arr{{3, 1, 4, 1}};

        static_assert(arr == values);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__nested_aggregates) {
        constexpr array<point, 2> elided{1, 2, 3, 4};
        constexpr array<point, 2> braced{{{.x=1, .y=2}, {.x=3, .y=4}}};

        static_assert(elided[1] == point{.x=3, .y=4});
        static_assert(elided == braced);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__copy_list) {
        const string_array arr = {"a", "b"};

        EXPECT_EQ(arr[0], "a");
        EXPECT_EQ(arr[1], "b");
        EXPECT_EQ(arr[2], "");
    }

    TEST_F(constructor_tests, aggregate_initialization__rejects_too_many) {
        static_assert(
            brace_constructible<
                array<std::int32_t, 2>,
                std::int32_t,
                std::int32_t
            >
        );
        static_assert(
            !brace_constructible<
                array<std::int32_t, 2>,
                std::int32_t,
                std::int32_t,
                std::int32_t
            >
        );
        static_assert(!brace_constructible<empty_array, std::int32_t>);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__rejects_narrowing) {
        static_assert(!brace_constructible<array<std::int32_t, 2>, double>);
        static_assert(!brace_constructible<array<char, 2>, std::int32_t>);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__rejects_wrong_type) {
        static_assert(!brace_constructible<int_array, std::string>);
        static_assert(!brace_constructible<string_array, std::int32_t>);

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__without_default) {
        constexpr array<no_default, 2> arr{1, 2};

        static_assert(arr[0].value == 1);
        static_assert(arr[1].value == 2);
        static_assert(
            !brace_constructible<array<no_default, 2>, std::int32_t>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__explicit_default) {
        static_assert(
            brace_constructible<
                array<explicit_default, 2>,
                std::int32_t,
                std::int32_t
            >
        );
        static_assert(
            !brace_constructible<array<explicit_default, 2>, std::int32_t>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__moves_rvalues) {
        auto value = std::make_unique<std::int32_t>(42);
        const std::int32_t* const address = value.get();

        const move_only_array arr{std::move(value)};

        EXPECT_EQ(value, nullptr);
        EXPECT_EQ(arr[0].get(), address);
        EXPECT_EQ(arr[1], nullptr);
    }

    TEST_F(constructor_tests, aggregate_initialization__is_nothrow) {
        static_assert(noexcept(int_array{1, 2}));
        static_assert(!noexcept(string_array{"a"}));

        SUCCEED();
    }

    TEST_F(constructor_tests, aggregate_initialization__const_elements) {
        constexpr array<const std::int32_t, 3> arr{1, 2, 3};

        static_assert(arr[2] == 3);
        static_assert(
            std::is_same_v<decltype(arr.begin()), const std::int32_t*>
        );
        static_assert(
            !std::is_copy_assignable_v<array<const std::int32_t, 3>>
        );

        SUCCEED();
    }

    TEST_F(constructor_tests, deduction_guide__deduces_type_and_size) {
        [[maybe_unused]]
        constexpr array arr{1, 2, 3};

        static_assert(
            std::is_same_v<decltype(arr),
            const array<std::int32_t, 3>>
        );

        [[maybe_unused]]
        const array strings{std::string("a"), std::string("b")};

        static_assert(
            std::is_same_v<decltype(strings), const array<std::string, 2>>
        );
        SUCCEED();
    }

    TEST_F(constructor_tests, deduction_guide__rejects_mixed_types) {
        static_assert(deducible<std::int32_t, std::int32_t>);
        static_assert(!deducible<std::int32_t, double>);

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

    TEST_F(constructor_tests, copy_constructor__copies) {
        const string_array src_arr{"a", "b", "c"};

        const string_array dst_arr = src_arr;

        EXPECT_EQ(src_arr, (string_array{"a", "b", "c"}));
        EXPECT_EQ(dst_arr, (string_array{"a", "b", "c"}));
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
        constexpr empty_array arr;
        constexpr empty_array other{};

        static_assert(arr.empty());
        static_assert(other.size() == 0);
        static_assert(
            std::is_default_constructible_v<array<no_default, 0>>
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

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<int_array>);
        static_assert(std::is_nothrow_destructible_v<string_array>);

        SUCCEED();
    }

    TEST_F(destructor_tests, destroys_elements) {
        const auto value = std::make_shared<std::int32_t>(42);

        {
            const array<std::shared_ptr<std::int32_t>, 3> arr{value, value};

            EXPECT_EQ(value.use_count(), 3);
        }

        EXPECT_EQ(value.use_count(), 1);
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment__is_trivial) {
        static_assert(std::is_trivially_copy_assignable_v<int_array>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment__copies) {
        const string_array src_arr{"a", "b", "c"};
        string_array dst_arr{"x"};

        dst_arr = src_arr;

        EXPECT_EQ(src_arr, (string_array{"a", "b", "c"}));
        EXPECT_EQ(dst_arr, (string_array{"a", "b", "c"}));
    }

    TEST_F(operator_tests, move_assignment__is_assignable) {
        static_assert(std::is_move_assignable_v<move_only_array>);
        static_assert(!std::is_copy_assignable_v<move_only_array>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment__is_nothrow) {
        static_assert(std::is_nothrow_move_assignable_v<int_array>);
        static_assert(std::is_nothrow_move_assignable_v<move_only_array>);

        SUCCEED();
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
        static_assert(values[2] == 4);

        int_array arr = values;
        arr[2] = 9;

        EXPECT_EQ(arr[2], 9);
        EXPECT_EQ(&arr[3], &arr.values[3]);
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

    #ifndef NDEBUG
        TEST_F(operator_tests, subscript__asserts_in_range) {
            int_array arr = values;
            std::size_t pos = 4;

            EXPECT_DEATH(static_cast<void>(arr[pos]), "out of range");
            EXPECT_DEATH(
                static_cast<void>(std::as_const(arr)[pos]),
                "out of range"
            );
        }
    #endif

    TEST_F(operator_tests, equality__true_cases) {
        static_assert(values == int_array{3, 1, 4, 1});
        static_assert(empty_array() == empty_array());

        SUCCEED();
    }

    TEST_F(operator_tests, equality__false_cases) {
        static_assert(values != int_array{3, 1, 4, 2});
        static_assert(values != int_array{});

        SUCCEED();
    }

    TEST_F(operator_tests, equality__not_comparable) {
        static_assert(
            !std::equality_comparable<array<unordered, 2>>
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
        static_assert((values <=> int_array{3, 1, 4, 1}) == 0);
        static_assert((values <=> int_array{3, 1, 5, 0}) < 0);
        static_assert((values <=> int_array{3, 0, 9, 9}) > 0);

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__relational_operators) {
        static_assert(values < int_array{3, 2});
        static_assert(values <= values);
        static_assert(values > int_array{3, 1, 4});
        static_assert(values >= int_array{});

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__weak_ordering) {
        using less_array = array<less_only, 2>;
        constexpr less_array lhs{1, 2};
        constexpr less_array rhs{1, 3};

        static_assert(
            std::is_same_v<decltype(lhs <=> rhs), std::weak_ordering>
        );
        static_assert((lhs <=> rhs) == std::weak_ordering::less);
        static_assert((rhs <=> lhs) == std::weak_ordering::greater);
        static_assert((lhs <=> lhs) == std::weak_ordering::equivalent);

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__partial_ordering) {
        constexpr double nan = std::numeric_limits<double>::quiet_NaN();
        constexpr array lhs{1.0, nan};
        constexpr array rhs{1.0, 2.0};

        EXPECT_EQ(lhs <=> rhs, std::partial_ordering::unordered);
        EXPECT_EQ(
            (array{1.0} <=> array{2.0}),
            std::partial_ordering::less
        );
    }

    TEST_F(operator_tests, three_way__strings) {
        const string_array lhs{"apple", "banana"};
        const string_array rhs{"apple", "cherry"};

        EXPECT_TRUE(lhs < rhs);
        EXPECT_TRUE((lhs <=> lhs) == 0);
    }

    TEST_F(operator_tests, three_way__signed_integers) {
        expect_orders_like_std_array<signed char>(-1, 1);
        expect_orders_like_std_array<std::int16_t>(-1, 1);
        expect_orders_like_std_array<std::int32_t>(
            std::numeric_limits<std::int32_t>::min(),
            std::numeric_limits<std::int32_t>::max()
        );
        expect_orders_like_std_array<std::int64_t>(-1, 1);
    }

    TEST_F(operator_tests, three_way__unsigned_integers) {
        // Their low bytes order the other way round than the values do.
        expect_orders_like_std_array<std::uint16_t>(0x00FF, 0x0100);
        expect_orders_like_std_array<std::uint32_t>(0x00FFU, 0x0100U);
        expect_orders_like_std_array<std::uint64_t>(0x1, ~0x0ULL);
    }

    TEST_F(operator_tests, three_way__bytes) {
        expect_orders_like_std_array<std::uint8_t>(0x1, 0xFF);
        expect_orders_like_std_array<char>('a', 'b');
        expect_orders_like_std_array<std::byte>(
            std::byte{1},
            std::byte{0xFF}
        );
        expect_orders_like_std_array<bool>(false, true);
    }

    TEST_F(operator_tests, three_way__long_arrays_are_constexpr) {
        constexpr array<std::int32_t, 40> lhs{};
        constexpr array<std::int32_t, 40> rhs = [] -> array<std::int32_t, 40> {
            array<std::int32_t, 40> result{};
            result[37] = 1;
            return result;
        }();

        static_assert((lhs <=> lhs) == 0);
        static_assert(lhs < rhs);
        static_assert(rhs > lhs);

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__const_elements) {
        constexpr array<const std::int32_t, 2> lhs{1, 2};
        constexpr array<const std::int32_t, 2> rhs{1, 3};

        static_assert(lhs < rhs);

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__empty) {
        static_assert((empty_array() <=> empty_array()) == 0);

        SUCCEED();
    }

    TEST_F(operator_tests, three_way__not_comparable) {
        static_assert(
            !std::three_way_comparable<array<unordered, 2>>
        );
        static_assert(
            !std::totally_ordered<array<unordered, 2>>
        );

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, unchecked_at__returns_element) {
        int_array arr = values;

        for (std::size_t i = 0; i < arr.size(); ++i) {
            EXPECT_EQ(&arr.unchecked_at(i), &arr.values[i]) << "at " << i;
            EXPECT_EQ(
                &std::as_const(arr).unchecked_at(i),
                &arr.values[i]
            ) << "at " << i;
        }

        arr.unchecked_at(1) = 5;

        EXPECT_THAT(arr, ::testing::ElementsAre(3, 5, 4, 1));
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
        static_assert(values.unchecked_at(0) == 3);
        static_assert(values.unchecked_at(3) == 1);

        constexpr int_array arr = [] {
            int_array result = values;
            result.unchecked_at(2) = 9;
            return result;
        }();

        static_assert(arr == int_array{3, 1, 9, 1});

        SUCCEED();
    }

    #ifndef NDEBUG
        TEST_F(method_tests, unchecked_at__asserts_in_range) {
            int_array arr = values;
            const int_array& const_arr = arr;
            empty_array empty_arr;

            EXPECT_DEATH(
                static_cast<void>(arr.unchecked_at(4)), "out of range"
            );
            EXPECT_DEATH(
                static_cast<void>(const_arr.unchecked_at(4)),
                "out of range"
            );
            EXPECT_DEATH(
                static_cast<void>(empty_arr.unchecked_at(0)),
                "out of range"
            );
        }
    #endif

    TEST_F(method_tests, try_at__returns_element) {
        int_array arr = values;

        for (std::size_t i = 0; i < arr.size(); ++i) {
            const auto element = arr.try_at(i);
            const auto const_element = std::as_const(arr).try_at(i);

            ASSERT_TRUE(element.has_value()) << "at " << i;
            ASSERT_TRUE(const_element.has_value()) << "at " << i;
            EXPECT_EQ(&element->get(), &arr.values[i]) << "at " << i;
            EXPECT_EQ(&const_element->get(), &arr.values[i]) << "at " << i;
        }
    }

    TEST_F(method_tests, try_at__writes_through) {
        string_array arr{"a", "b", "c"};

        const auto element = arr.try_at(1);
        ASSERT_TRUE(element.has_value());
        element->get() = "z";

        EXPECT_THAT(arr, ::testing::ElementsAre("a", "z", "c"));
    }

    TEST_F(method_tests, try_at__does_not_copy) {
        move_only_array arr{
            std::make_unique<std::int32_t>(1),
            std::make_unique<std::int32_t>(2)
        };

        const auto element = arr.try_at(1);

        ASSERT_TRUE(element.has_value());
        EXPECT_EQ(&element->get(), &arr.values[1]);
        EXPECT_EQ(*element->get(), 2);
    }

    TEST_F(method_tests, try_at__out_of_range_is_nullopt) {
        constexpr std::size_t max = std::numeric_limits<std::size_t>::max();
        int_array arr = values;
        const int_array& const_arr = arr;

        EXPECT_EQ(arr.try_at(4), std::nullopt);
        EXPECT_EQ(arr.try_at(max), std::nullopt);
        EXPECT_EQ(const_arr.try_at(4), std::nullopt);
        EXPECT_EQ(const_arr.try_at(max), std::nullopt);
    }

    TEST_F(method_tests, try_at__empty_is_nullopt) {
        empty_array arr;

        EXPECT_EQ(arr.try_at(0), std::nullopt);
        EXPECT_EQ(std::as_const(arr).try_at(0), std::nullopt);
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
        static_assert(noexcept(std::declval<const int_array&>().try_at(0)));

        SUCCEED();
    }

    TEST_F(method_tests, try_at__is_constexpr) {
        static_assert(values.try_at(2)->get() == 4);
        static_assert(!values.try_at(4).has_value());

        SUCCEED();
    }

    TEST_F(method_tests, at__returns_element) {
        int_array arr = values;

        EXPECT_EQ(arr.at(0), 3);
        EXPECT_EQ(&arr.at(3), &arr[3]);

        arr.at(1) = 5;

        EXPECT_EQ(arr[1], 5);
        EXPECT_EQ(std::as_const(arr).at(1), 5);
    }

    TEST_F(method_tests, at__throws_out_of_range) {
        int_array arr = values;
        const int_array& const_arr = arr;

        EXPECT_THROW(static_cast<void>(arr.at(4)), std::out_of_range);
        EXPECT_THROW(
            static_cast<void>(const_arr.at(100)),
            std::out_of_range
        );
        EXPECT_THROW(
            static_cast<void>(empty_array().at(0)),
            std::out_of_range
        );
    }

    TEST_F(method_tests, at__return_types) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().at(0)),
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().at(0)),
                const std::int32_t&
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, at__is_constexpr) {
        static_assert(values.at(2) == 4);

        SUCCEED();
    }

    TEST_F(method_tests, front__returns_first) {
        static_assert(values.front() == 3);

        int_array arr = values;
        arr.front() = 0;

        EXPECT_EQ(arr[0], 0);
        EXPECT_EQ(&arr.front(), arr.data());
    }

    TEST_F(method_tests, back__returns_last) {
        static_assert(values.back() == 1);

        int_array arr = values;
        arr.back() = 9;

        EXPECT_EQ(arr[3], 9);
        EXPECT_EQ(&arr.back(), arr.data() + 3);
    }

    TEST_F(method_tests, front__throws_when_empty) {
        empty_array arr;
        const empty_array& const_arr = arr;

        EXPECT_THROW(static_cast<void>(arr.front()), std::out_of_range);
        EXPECT_THROW(static_cast<void>(const_arr.front()), std::out_of_range);
    }

    TEST_F(method_tests, front__return_types) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().front()),
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().front()),
                const std::int32_t&
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_front__returns_element) {
        int_array arr = values;

        EXPECT_EQ(&arr.unchecked_front(), &arr.values[0]);
        EXPECT_EQ(&std::as_const(arr).unchecked_front(), &arr.values[0]);

        arr.unchecked_front() = 9;

        EXPECT_THAT(arr, ::testing::ElementsAre(9, 1, 4, 1));
    }

    TEST_F(method_tests, unchecked_front__return_types) {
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

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_front__is_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().unchecked_front()));
        static_assert(
            noexcept(std::declval<const int_array&>().unchecked_front())
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_front__is_constexpr) {
        static_assert(values.unchecked_front() == 3);

        constexpr int_array arr = [] {
            int_array result = values;
            result.unchecked_front() = 9;
            return result;
        }();

        static_assert(arr == int_array{9, 1, 4, 1});

        SUCCEED();
    }

    #ifndef NDEBUG
        TEST_F(method_tests, unchecked_front__asserts_not_empty) {
            empty_array arr;
            const empty_array& const_arr = arr;

            EXPECT_DEATH(
                static_cast<void>(arr.unchecked_front()),
                "unchecked_front: empty array"
            );
            EXPECT_DEATH(
                static_cast<void>(const_arr.unchecked_front()),
                "unchecked_front: empty array"
            );
        }
    #endif

    TEST_F(method_tests, try_front__returns_element) {
        int_array arr = values;

        const auto element = arr.try_front();
        const auto const_element = std::as_const(arr).try_front();

        ASSERT_TRUE(element.has_value());
        ASSERT_TRUE(const_element.has_value());
        EXPECT_EQ(&element->get(), &arr.values[0]);
        EXPECT_EQ(&const_element->get(), &arr.values[0]);
    }

    TEST_F(method_tests, try_front__single_element) {
        array arr{7};

        const auto element = arr.try_front();

        ASSERT_TRUE(element.has_value());
        EXPECT_EQ(&element->get(), &arr.values[0]);
    }

    TEST_F(method_tests, try_front__writes_through) {
        string_array arr{"a", "b", "c"};

        const auto element = arr.try_front();
        ASSERT_TRUE(element.has_value());
        element->get() = "z";

        EXPECT_THAT(arr, ::testing::ElementsAre("z", "b", "c"));
    }

    TEST_F(method_tests, try_front__does_not_copy) {
        move_only_array arr{
            std::make_unique<std::int32_t>(1),
            std::make_unique<std::int32_t>(2)
        };

        const auto element = arr.try_front();

        ASSERT_TRUE(element.has_value());
        EXPECT_EQ(*element->get(), 1);
    }

    TEST_F(method_tests, try_front__empty_is_nullopt) {
        empty_array arr;

        EXPECT_EQ(arr.try_front(), std::nullopt);
        EXPECT_EQ(std::as_const(arr).try_front(), std::nullopt);
    }

    TEST_F(method_tests, try_front__return_types) {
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

        SUCCEED();
    }

    TEST_F(method_tests, try_front__is_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().try_front()));
        static_assert(noexcept(std::declval<const int_array&>().try_front()));

        SUCCEED();
    }

    TEST_F(method_tests, try_front__is_constexpr) {
        static_assert(values.try_front()->get() == 3);
        static_assert(!empty_array().try_front().has_value());

        SUCCEED();
    }

    TEST_F(method_tests, back__throws_when_empty) {
        empty_array arr;
        const empty_array& const_arr = arr;

        EXPECT_THROW(static_cast<void>(arr.back()), std::out_of_range);
        EXPECT_THROW(static_cast<void>(const_arr.back()), std::out_of_range);
    }

    TEST_F(method_tests, back__return_types) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().back()),
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().back()),
                const std::int32_t&
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_back__returns_element) {
        int_array arr = values;

        EXPECT_EQ(&arr.unchecked_back(), &arr.values[3]);
        EXPECT_EQ(&std::as_const(arr).unchecked_back(), &arr.values[3]);

        arr.unchecked_back() = 9;

        EXPECT_THAT(arr, ::testing::ElementsAre(3, 1, 4, 9));
    }

    TEST_F(method_tests, unchecked_back__return_types) {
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

    TEST_F(method_tests, unchecked_back__is_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().unchecked_back()));
        static_assert(
            noexcept(std::declval<const int_array&>().unchecked_back())
        );

        SUCCEED();
    }

    TEST_F(method_tests, unchecked_back__is_constexpr) {
        static_assert(values.unchecked_back() == 1);

        constexpr int_array arr = [] -> int_array {
            int_array result = values;
            result.unchecked_back() = 9;
            return result;
        }();

        static_assert(arr == int_array{3, 1, 4, 9});

        SUCCEED();
    }

    #ifndef NDEBUG
        TEST_F(method_tests, unchecked_back__asserts_not_empty) {
            empty_array arr;
            const empty_array& const_arr = arr;

            EXPECT_DEATH(
                static_cast<void>(arr.unchecked_back()),
                "unchecked_back: empty array"
            );
            EXPECT_DEATH(
                static_cast<void>(const_arr.unchecked_back()),
                "unchecked_back: empty array"
            );
        }
    #endif

    TEST_F(method_tests, try_back__returns_element) {
        int_array arr = values;

        const auto element = arr.try_back();
        const auto const_element = std::as_const(arr).try_back();

        ASSERT_TRUE(element.has_value());
        ASSERT_TRUE(const_element.has_value());
        EXPECT_EQ(&element->get(), &arr.values[3]);
        EXPECT_EQ(&const_element->get(), &arr.values[3]);
    }

    TEST_F(method_tests, try_back__single_element) {
        array arr{7};

        const auto element = arr.try_back();

        ASSERT_TRUE(element.has_value());
        EXPECT_EQ(&element->get(), &arr.values[0]);
    }

    TEST_F(method_tests, try_back__writes_through) {
        string_array arr{"a", "b", "c"};

        const auto element = arr.try_back();
        ASSERT_TRUE(element.has_value());
        element->get() = "z";

        EXPECT_THAT(arr, ::testing::ElementsAre("a", "b", "z"));
    }

    TEST_F(method_tests, try_back__does_not_copy) {
        move_only_array arr{
            std::make_unique<std::int32_t>(1),
            std::make_unique<std::int32_t>(2)
        };

        const auto element = arr.try_back();

        ASSERT_TRUE(element.has_value());
        EXPECT_EQ(*element->get(), 2);
    }

    TEST_F(method_tests, try_back__empty_is_nullopt) {
        empty_array arr;

        EXPECT_EQ(arr.try_back(), std::nullopt);
        EXPECT_EQ(std::as_const(arr).try_back(), std::nullopt);
    }

    TEST_F(method_tests, try_back__return_types) {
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

    TEST_F(method_tests, try_back__is_nothrow) {
        static_assert(noexcept(std::declval<int_array&>().try_back()));
        static_assert(noexcept(std::declval<const int_array&>().try_back()));

        SUCCEED();
    }

    TEST_F(method_tests, try_back__is_constexpr) {
        static_assert(values.try_back()->get() == 1);
        static_assert(!empty_array().try_back().has_value());

        SUCCEED();
    }

    TEST_F(method_tests, data__points_at_values) {
        int_array arr = values;

        EXPECT_EQ(arr.data(), &arr.values[0]);
        EXPECT_EQ(std::as_const(arr).data(), &arr.values[0]);
    }

    TEST_F(method_tests, data__empty_is_null) {
        empty_array arr;

        EXPECT_EQ(arr.data(), nullptr);
        EXPECT_EQ(std::as_const(arr).data(), nullptr);
    }

    TEST_F(method_tests, as_span__keeps_size) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().as_span()),
                std::span<std::int32_t, 4>
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().as_span()),
                std::span<const std::int32_t, 4>
            >
        );
        static_assert(values.as_span()[2] == 4);

        SUCCEED();
    }

    TEST_F(method_tests, as_span__views_elements) {
        int_array arr = values;

        arr.as_span()[1] = 5;

        EXPECT_EQ(arr[1], 5);
        EXPECT_EQ(arr.as_span().data(), arr.data());
        EXPECT_TRUE(empty_array().as_span().empty());
    }

    TEST_F(method_tests, begin_end__span_elements) {
        int_array arr = values;

        EXPECT_EQ(arr.begin(), arr.data());
        EXPECT_EQ(arr.end(), arr.data() + 4);
        EXPECT_EQ(arr.cbegin(), arr.data());
        EXPECT_EQ(arr.cend(), arr.data() + 4);
        EXPECT_THAT(arr, ::testing::ElementsAre(3, 1, 4, 1));
    }

    TEST_F(method_tests, begin_end__const_iterators) {
        static_assert(
            std::is_same_v<
                decltype(std::declval<const int_array&>().begin()),
                const std::int32_t*
            >
        );
        static_assert(
            std::is_same_v<
                decltype(std::declval<int_array&>().cbegin()),
                const std::int32_t*
            >
        );

        SUCCEED();
    }

    TEST_F(method_tests, begin_end__empty) {
        empty_array arr;

        EXPECT_EQ(arr.begin(), arr.end());
        EXPECT_EQ(arr.rbegin(), arr.rend());
    }

    TEST_F(method_tests, rbegin_rend__reverse) {
        constexpr int_array arr = values;
        int_array mutable_arr = values;

        EXPECT_THAT(
            std::vector(arr.rbegin(), arr.rend()),
            ::testing::ElementsAre(1, 4, 1, 3)
        );
        EXPECT_THAT(
            std::vector(arr.crbegin(), arr.crend()),
            ::testing::ElementsAre(1, 4, 1, 3)
        );

        *mutable_arr.rbegin() = 7;

        EXPECT_EQ(mutable_arr[3], 7);
    }

    TEST_F(method_tests, empty__true_case) {
        static_assert(empty_array::empty());
        static_assert(empty_array().empty());

        SUCCEED();
    }

    TEST_F(method_tests, empty__false_case) {
        static_assert(!int_array::empty());
        static_assert(!values.empty());

        SUCCEED();
    }

    TEST_F(method_tests, size__returns_n) {
        static_assert(int_array::size() == 4);
        static_assert(values.size() == 4);
        static_assert(empty_array::size() == 0);
        static_assert(std::ranges::size(values) == 4);

        SUCCEED();
    }

    TEST_F(method_tests, max_size__returns_n) {
        static_assert(int_array::max_size() == 4);
        static_assert(empty_array::max_size() == 0);

        SUCCEED();
    }

    TEST_F(method_tests, fill__sets_every_element) {
        string_array arr{"a", "b", "c"};

        arr.fill("z");

        EXPECT_THAT(arr, ::testing::Each("z"));
    }

    TEST_F(method_tests, fill__sets_structs) {
        array<point, 5> arr{};

        arr.fill({1, 2});

        EXPECT_THAT(arr, ::testing::Each(point{1, 2}));
    }

    TEST_F(method_tests, fill__takes_own_element) {
        array<struct point, 3> arr{1, 2, 3, 4, 5, 6};

        arr.fill(arr[1]);

        EXPECT_THAT(arr, ::testing::Each(point{3, 4}));
    }

    TEST_F(method_tests, fill__without_copy_constructor) {
        static_assert(std::is_trivially_copyable_v<struct copy_deleted>);
        array<struct copy_deleted, 3> arr;
        struct copy_deleted value;
        value.value = 7;

        arr.fill(value);

        EXPECT_EQ(arr[0].value, 7);
        EXPECT_EQ(arr[2].value, 7);
    }

    TEST_F(method_tests, fill__is_constexpr) {
        constexpr int_array arr = [] {
            int_array result;
            result.fill(7);
            return result;
        }();

        static_assert(arr == int_array{7, 7, 7, 7});

        SUCCEED();
    }

    TEST_F(method_tests, swap__exchanges_elements) {
        string_array lhs{"a", "b", "c"};
        string_array rhs{"x", "y", "z"};

        lhs.swap(rhs);

        EXPECT_EQ(lhs, (string_array{"x", "y", "z"}));
        EXPECT_EQ(rhs, (string_array{"a", "b", "c"}));
    }

    TEST_F(method_tests, swap__friend_exchanges_elements) {
        move_only_array lhs{std::make_unique<std::int32_t>(1)};
        move_only_array rhs{std::make_unique<std::int32_t>(2)};

        using std::swap;
        swap(lhs, rhs);

        EXPECT_EQ(*lhs[0], 2);
        EXPECT_EQ(*rhs[0], 1);
        EXPECT_EQ(lhs[1], nullptr);
    }

    TEST_F(method_tests, swap__is_nothrow) {
        static_assert(std::is_nothrow_swappable_v<int_array>);
        static_assert(std::is_nothrow_swappable_v<move_only_array>);
        static_assert(
            std::is_nothrow_swappable_v<array<struct throwing_move, 0>>
        );

        SUCCEED();
    }

    TEST_F(method_tests, swap__is_not_nothrow) {
        static_assert(
            !std::is_nothrow_swappable_v<array<struct throwing_move, 2>>
        );

        SUCCEED();
    }

    TEST_F(method_tests, standard_library__sorts) {
        constexpr int_array sorted = [] {
            int_array result = values;
            std::ranges::sort(result);
            return result;
        }();

        static_assert(sorted == int_array{1, 1, 3, 4});

        SUCCEED();
    }

    // ── Function Tests ──────────────────────────────────────────────────────
    TEST_F(function_tests, get__returns_element) {
        static_assert(containers::get<0>(values) == 3);
        static_assert(containers::get<3>(values) == 1);

        int_array arr = values;
        containers::get<1>(arr) = 8;

        EXPECT_EQ(arr[1], 8);
    }

    TEST_F(function_tests, get__value_categories) {
        static_assert(
            std::is_same_v<
                decltype(containers::get<0>(std::declval<int_array&>())),
                std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(
                    containers::get<0>(std::declval<const int_array&>())
                ),
                const std::int32_t&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(containers::get<0>(std::declval<int_array>())),
                std::int32_t&&
            >
        );
        static_assert(
            std::is_same_v<
                decltype(
                    containers::get<0>(std::declval<const int_array>())
                ),
                const std::int32_t&&
            >
        );

        SUCCEED();
    }

    TEST_F(function_tests, get__moves_from_rvalue) {
        move_only_array arr{std::make_unique<std::int32_t>(42)};

        const std::unique_ptr<std::int32_t> value = containers::get<0>(
            std::move(arr)
        );

        EXPECT_EQ(*value, 42);
        EXPECT_EQ(arr[0], nullptr);
    }

    TEST_F(function_tests, tuple_size__is_n) {
        static_assert(std::tuple_size_v<int_array> == 4);
        static_assert(std::tuple_size_v<const int_array> == 4);
        static_assert(std::tuple_size_v<empty_array> == 0);

        SUCCEED();
    }

    TEST_F(function_tests, tuple_element__is_t) {
        static_assert(std::is_same_v<std::tuple_element_t<0, int_array>, std::int32_t>);
        static_assert(
            std::is_same_v<
                std::tuple_element_t<2, const string_array>,
                const std::string
            >
        );

        SUCCEED();
    }

    TEST_F(function_tests, structured_binding__unpacks) {
        const auto [a, b, c, d] = values;

        EXPECT_EQ(a, 3);
        EXPECT_EQ(b, 1);
        EXPECT_EQ(c, 4);
        EXPECT_EQ(d, 1);
    }

    TEST_F(function_tests, structured_binding__binds_references) {
        int_array arr = values;

        auto& [a, b, c, d] = arr;
        c = 0;

        EXPECT_EQ(arr[2], 0);
        EXPECT_EQ(&a, &arr[0]);
        static_cast<void>(b);
        static_cast<void>(d);
    }

    TEST_F(function_tests, to_array__copies_c_array) {
        constexpr std::int32_t raw[] = {5, 6, 7};
        constexpr array<std::int32_t, 3> arr = to_array(raw);

        static_assert(
            std::is_same_v<decltype(arr),
            const array<std::int32_t, 3>>
        );
        static_assert(arr == array{5, 6, 7});

        SUCCEED();
    }

    TEST_F(function_tests, to_array__copies_string_literal) {
        constexpr array<char, 3> arr = to_array("hi");

        static_assert(std::is_same_v<decltype(arr), const array<char, 3>>);
        static_assert(arr == array{'h', 'i', '\0'});

        SUCCEED();
    }

    TEST_F(function_tests, to_array__moves_c_array) {
        std::unique_ptr<std::int32_t> raw[] = {
            std::make_unique<std::int32_t>(1),
            std::make_unique<std::int32_t>(2)
        };

        const auto arr = containers::to_array(std::move(raw));

        static_assert(std::is_same_v<decltype(arr), const move_only_array>);
        EXPECT_EQ(*arr[0], 1);
        EXPECT_EQ(*arr[1], 2);
        EXPECT_EQ(raw[0], nullptr);
    }
} // namespace containers::array_testing
