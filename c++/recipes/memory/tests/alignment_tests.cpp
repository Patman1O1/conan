// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <bit>
#include <compare>
#include <functional>
#include <limits>
#include <new>
#include <optional>
#include <ranges>
#include <type_traits>
#include <unordered_set>
#include <utility>

// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <algorithm>
#include <array>
#include <bit>
#include <compare>
#include <concepts>
#include <functional>
#include <limits>
#include <memory>
#include <new>
#include <optional>
#include <ranges>
#include <type_traits>
#include <unordered_set>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <memory/alignment.hpp>

namespace memory::alignment_tests {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class trait_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class static_method_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class hash_tests : public ::testing::Test {};

        // ── Constants ───────────────────────────────────────────────────────
        constexpr auto powers_of_two = [] {
            std::array<
                std::size_t,
                std::numeric_limits<std::size_t>::digits
            > result{};

            for (std::size_t i = 0; i < result.size(); ++i) {
                result[i] = std::size_t{1} << i;
            }

            return result;
        }();

        static_assert(powers_of_two.front() == 1);
        static_assert(
            powers_of_two.back() ==
            (std::numeric_limits<std::size_t>::max() / 2) + 1
        );

        constexpr std::array non_powers_of_two{
            std::size_t{0},
            std::size_t{3},
            std::size_t{5},
            std::size_t{6},
            std::size_t{7},
            std::size_t{12},
            std::size_t{100},
            std::size_t{1023},
            std::size_t{1025},
            powers_of_two.back() - 1,
            powers_of_two.back() + 1,
            std::numeric_limits<std::size_t>::max() - 1,
            std::numeric_limits<std::size_t>::max()
        };

        static_assert(std::ranges::none_of(
            non_powers_of_two,
            [](const std::size_t value) { return std::has_single_bit(value); }
        ));

        // ── Functions ───────────────────────────────────────────────────────
        // Unwraps construct() for values the test knows are valid.
        constexpr auto make(const std::size_t val) -> alignment {
            return alignment::construct(val).value();
        }

        // ── Structs ─────────────────────────────────────────────────────────
        struct alignas(64) over_aligned { unsigned char bytes[64]; };

        struct polymorphic_base {
            virtual ~polymorphic_base() = default;
        };

        struct alignas(32) polymorphic_derived : polymorphic_base {};
    } // namespace


    // ── Trait Tests ─────────────────────────────────────────────────────────
    TEST_F(trait_tests, size_matches_size_t) {
        static_assert(sizeof(std::size_t) == sizeof(alignment));

        SUCCEED();
    }

    TEST_F(trait_tests, alignment_matches_size_t) {
        static_assert(alignof(std::size_t) == alignof(alignment));

        SUCCEED();
    }

    TEST_F(trait_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<alignment>);

        SUCCEED();
    }

    TEST_F(trait_tests, is_standard_layout) {
        static_assert(std::is_standard_layout_v<alignment>);

        SUCCEED();
    }

    TEST_F(trait_tests, is_not_an_aggregate) {
        // An aggregate could be brace-initialized with any value, which
        // would bypass construct().
        static_assert(!std::is_aggregate_v<alignment>);

        SUCCEED();
    }

    TEST_F(trait_tests, not_constructible_from_integers) {
        // The invariant is only kept if the private constructor can't be
        // reached.
        static_assert(!std::is_constructible_v<alignment, std::size_t>);
        static_assert(!std::is_constructible_v<alignment, int>);
        static_assert(!std::is_constructible_v<alignment, unsigned>);
        static_assert(!std::is_constructible_v<alignment, std::align_val_t>);

        SUCCEED();
    }

    TEST_F(trait_tests, not_convertible_from_integers) {
        static_assert(!std::is_convertible_v<std::size_t, alignment>);
        static_assert(!std::is_convertible_v<int, alignment>);
        static_assert(!std::is_convertible_v<std::align_val_t, alignment>);

        SUCCEED();
    }

    TEST_F(trait_tests, explicitly_convertible_to_size_t) {
        static_assert(std::is_constructible_v<std::size_t, alignment>);
        static_assert(!std::is_convertible_v<alignment, std::size_t>);

        SUCCEED();
    }

    TEST_F(trait_tests, explicitly_convertible_to_align_val_t) {
        static_assert(std::is_constructible_v<std::align_val_t, alignment>);
        static_assert(!std::is_convertible_v<alignment, std::align_val_t>);

        SUCCEED();
    }

    TEST_F(trait_tests, not_convertible_to_other_types) {
        static_assert(!std::is_convertible_v<alignment, bool>);
        static_assert(!std::is_convertible_v<alignment, int>);

        SUCCEED();
    }

    TEST_F(trait_tests, models_standard_concepts) {
        static_assert(std::semiregular<alignment>);
        static_assert(std::regular<alignment>);
        static_assert(std::equality_comparable<alignment>);
        static_assert(std::totally_ordered<alignment>);
        static_assert(std::three_way_comparable<alignment, std::strong_ordering>);

        SUCCEED();
    }

    TEST_F(trait_tests, is_nothrow_swappable) {
        static_assert(std::is_swappable_v<alignment>);
        static_assert(std::is_nothrow_swappable_v<alignment>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor) {
        static_assert(std::is_default_constructible_v<alignment>);
        static_assert(!std::is_trivially_default_constructible_v<alignment>);
        static_assert(std::is_nothrow_default_constructible_v<alignment>);

        SUCCEED();
    }

    TEST_F(constructor_tests, default_constructor_is_one) {
        static_assert(alignment().value() == 1);
        static_assert(alignment{} == make(1));

        const alignment align;
        EXPECT_EQ(align.value(), 1U);
        EXPECT_EQ(align, alignment::of<char>());
    }

    TEST_F(constructor_tests, copy_constructor) {
        static_assert(std::is_copy_constructible_v<alignment>);
        static_assert(std::is_trivially_copy_constructible_v<alignment>);
        static_assert(std::is_nothrow_copy_constructible_v<alignment>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_preserves_value) {
        static_assert([] {
            const alignment original = make(64);
            const alignment copy(original);
            return copy == original;
        }());

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const alignment original = make(power);
            const alignment copy(original);

            EXPECT_EQ(copy, original);
            EXPECT_EQ(copy.value(), power);
        }
    }

    TEST_F(constructor_tests, move_constructor) {
        static_assert(std::is_move_constructible_v<alignment>);
        static_assert(std::is_trivially_move_constructible_v<alignment>);
        static_assert(std::is_nothrow_move_constructible_v<alignment>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_preserves_value) {
        static_assert([] {
            alignment source = make(64);
            const alignment moved(std::move(source));
            return moved.value() == 64;
        }());

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            alignment source = make(power);
            const alignment moved(std::move(source));

            EXPECT_EQ(moved.value(), power);
        }
    }

    TEST_F(constructor_tests, moved_from_object_is_still_valid) {
        // Moving a trivially copyable type copies it, so the source keeps
        // its value. Either way it must still hold a power of two.
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            alignment source = make(power);
            [[maybe_unused]] const alignment moved(std::move(source));

            EXPECT_TRUE(std::has_single_bit(source.value()));
        }
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<alignment>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<alignment>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<alignment>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_usable_in_constant_expressions) {
        // Each of these ends an alignment's lifetime during constant
        // evaluation, which requires a constexpr destructor.
        static_assert([] {
            std::optional<alignment> align = alignment::construct(16);
            align.reset();
            return !align.has_value();
        }());

        static_assert([] {
            std::allocator<alignment> allocator;
            alignment* ptr = allocator.allocate(1);
            std::construct_at(ptr, make(32));
            const bool ok = ptr->value() == 32;
            std::destroy_at(ptr);
            allocator.deallocate(ptr, 1);
            return ok;
        }());

        SUCCEED();
    }

    // ── Static Method Tests ─────────────────────────────────────────────────
    TEST_F(static_method_tests, construct_signature) {
        static_assert(std::is_same_v<
            decltype(alignment::construct(std::size_t{1})),
            std::optional<alignment>
        >);
        static_assert(std::is_same_v<
            decltype(alignment::construct(std::align_val_t{1})),
            std::optional<alignment>
        >);
        static_assert(noexcept(alignment::construct(std::size_t{1})));
        static_assert(noexcept(alignment::construct(std::align_val_t{1})));

        SUCCEED();
    }

    TEST_F(static_method_tests, construct_accepts_positive_powers_of_two) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const auto result = alignment::construct(power);
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->value(), power);
        }
    }

    TEST_F(static_method_tests, construct_rejects_zero) {
        static_assert(!alignment::construct(std::size_t{0}).has_value());
        EXPECT_EQ(alignment::construct(std::size_t{0}), std::nullopt);
    }

    TEST_F(static_method_tests, construct_rejects_non_powers_of_two) {
        for (const std::size_t value : non_powers_of_two) {
            SCOPED_TRACE(value);
            EXPECT_EQ(alignment::construct(value), std::nullopt);
        }
    }

    TEST_F(static_method_tests, construct_rejects_neighbours_of_powers_of_two) {
        // power + 1 is only a power of two when power == 1, and power - 1
        // only when power == 2.
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            if (power != 1) {
                EXPECT_EQ(alignment::construct(power + 1), std::nullopt);
            }
            if (power != 2) {
                EXPECT_EQ(alignment::construct(power - 1), std::nullopt);
            }
        }
    }

    TEST_F(static_method_tests, construct_works_in_constant_expressions) {
        static_assert(std::ranges::all_of(
            powers_of_two,
            [](const std::size_t power) {
                return alignment::construct(power).has_value();
            }
        ));
        static_assert(std::ranges::none_of(
            non_powers_of_two,
            [](const std::size_t value) {
                return alignment::construct(value).has_value();
            }
        ));

        SUCCEED();
    }

    TEST_F(
        static_method_tests,
        construct_align_val_t_accepts_every_power_of_two
    ) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const auto result = alignment::construct(std::align_val_t{power});
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->value(), power);
        }
    }

    TEST_F(
        static_method_tests,
        construct_align_val_t_rejects_non_powers_of_two
    ) {
        for (const std::size_t value : non_powers_of_two) {
            SCOPED_TRACE(value);
            EXPECT_EQ(alignment::construct(std::align_val_t{value}), std::nullopt);
        }
    }

    TEST_F(static_method_tests, construct_overloads_agree) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(
                alignment::construct(power),
                alignment::construct(std::align_val_t{power})
            );
        }

        for (const std::size_t value : non_powers_of_two) {
            SCOPED_TRACE(value);
            EXPECT_EQ(
                alignment::construct(value),
                alignment::construct(std::align_val_t{value})
            );
        }
    }

    TEST_F(static_method_tests, unchecked_construct_signature) {
        static_assert(std::is_same_v<
            decltype(alignment::unchecked_construct(std::size_t{1})),
            alignment
        >);
        static_assert(std::is_same_v<
            decltype(alignment::unchecked_construct(std::align_val_t{1})),
            alignment
        >);
        static_assert(noexcept(alignment::unchecked_construct(std::size_t{1})));
        static_assert(noexcept(alignment::unchecked_construct(std::align_val_t{1})));

        SUCCEED();
    }

    TEST_F(static_method_tests, unchecked_construct_accepts_every_power_of_two) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(alignment::unchecked_construct(power).value(), power);
        }
    }

    TEST_F(
        static_method_tests,
        unchecked_construct_align_val_t_accepts_every_power_of_two
    ) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(
                alignment::unchecked_construct(std::align_val_t{power}).value(),
                power
            );
        }
    }

    TEST_F(static_method_tests, unchecked_construct_overloads_agree) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(
                alignment::unchecked_construct(power),
                alignment::unchecked_construct(std::align_val_t{power})
            );
        }
    }

    TEST_F(static_method_tests, unchecked_construct_agrees_with_construct) {
        // For valid input, skipping the check must not change the result.
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(alignment::unchecked_construct(power), make(power));
            EXPECT_EQ(
                alignment::unchecked_construct(std::align_val_t{power}),
                *alignment::construct(std::align_val_t{power})
            );
        }
    }

    TEST_F(static_method_tests, unchecked_construct_agrees_with_of) {
        EXPECT_EQ(alignment::unchecked_construct(alignof(char)), alignment::of<char>());
        EXPECT_EQ(alignment::unchecked_construct(alignof(int)), alignment::of<int>());
        EXPECT_EQ(alignment::unchecked_construct(alignof(double)), alignment::of<double>());
        EXPECT_EQ(
            alignment::unchecked_construct(alignof(over_aligned)),
            alignment::of<over_aligned>()
        );
    }

    TEST_F(static_method_tests, unchecked_construct_one_is_default) {
        static_assert(alignment::unchecked_construct(std::size_t{1}) == alignment());
        static_assert(alignment::unchecked_construct(std::align_val_t{1}) == alignment());

        EXPECT_EQ(alignment::unchecked_construct(std::size_t{1}), alignment());
    }

    TEST_F(static_method_tests, unchecked_construct_results_behave_like_checked_ones) {
        // An alignment from unchecked_construct must work with every method
        // exactly like one from construct.
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const alignment unchecked = alignment::unchecked_construct(power);
            const alignment checked = make(power);

            EXPECT_EQ(unchecked.align_val(), checked.align_val());
            EXPECT_EQ(unchecked.log2(), checked.log2());
            EXPECT_EQ(unchecked.mask(), checked.mask());
            EXPECT_EQ(std::hash<alignment>{}(unchecked), std::hash<alignment>{}(checked));
        }
    }

    TEST_F(static_method_tests, unchecked_construct_works_in_constant_expressions) {
        static_assert(std::ranges::all_of(
            powers_of_two,
            [](const std::size_t power) {
                return alignment::unchecked_construct(power).value() == power &&
                       alignment::unchecked_construct(std::align_val_t{power}) ==
                           alignment::construct(power);
            }
        ));

        SUCCEED();
    }

    TEST_F(static_method_tests, of_signature) {
        static_assert(std::is_same_v<decltype(alignment::of<int>()), alignment>);
        static_assert(noexcept(alignment::of<int>()));

        SUCCEED();
    }

    TEST_F(static_method_tests, of_matches_alignof) {
        static_assert(alignment::of<char>().value() == 1);
        static_assert(alignment::of<unsigned char>().value() == 1);
        static_assert(alignment::of<std::byte>().value() == 1);

        EXPECT_EQ(alignment::of<short>().value(), alignof(short));
        EXPECT_EQ(alignment::of<int>().value(), alignof(int));
        EXPECT_EQ(alignment::of<long long>().value(), alignof(long long));
        EXPECT_EQ(alignment::of<double>().value(), alignof(double));
        EXPECT_EQ(alignment::of<long double>().value(), alignof(long double));
        EXPECT_EQ(alignment::of<void*>().value(), alignof(void*));
        EXPECT_EQ(
            alignment::of<std::max_align_t>().value(),
            alignof(std::max_align_t)
        );
    }

    TEST_F(static_method_tests, of_ignores_cv_qualifiers) {
        static_assert(alignment::of<const int>() == alignment::of<int>());
        static_assert(alignment::of<volatile double>() == alignment::of<double>());
        static_assert(
            alignment::of<const volatile over_aligned>() ==
            alignment::of<over_aligned>()
        );

        SUCCEED();
    }

    TEST_F(static_method_tests, of_respects_alignas) {
        static_assert(alignment::of<over_aligned>().value() == 64);
        EXPECT_EQ(alignment::of<over_aligned>().value(), 64U);
        EXPECT_EQ(alignment::of<polymorphic_derived>().value(), 32U);
    }

    TEST_F(static_method_tests, of_arrays_and_aggregates) {
        EXPECT_EQ(alignment::of<int[10]>(), alignment::of<int>());
        EXPECT_EQ(alignment::of<over_aligned[4]>(), alignment::of<over_aligned>());

        struct mixed { char c; double d; };
        EXPECT_EQ(alignment::of<mixed>(), alignment::of<double>());
    }

    TEST_F(static_method_tests, of_always_holds_a_power_of_two) {
        EXPECT_TRUE(std::has_single_bit(alignment::of<char>().value()));
        EXPECT_TRUE(std::has_single_bit(alignment::of<int>().value()));
        EXPECT_TRUE(std::has_single_bit(alignment::of<long double>().value()));
        EXPECT_TRUE(std::has_single_bit(alignment::of<std::max_align_t>().value()));
        EXPECT_TRUE(std::has_single_bit(alignment::of<over_aligned>().value()));
    }

    TEST_F(static_method_tests, of_val_signature) {
        static_assert(std::is_same_v<decltype(alignment::of_val(0)), alignment>);
        static_assert(noexcept(alignment::of_val(0)));

        SUCCEED();
    }

    TEST_F(static_method_tests, of_val_matches_of) {
        constexpr int i = 0;
        constexpr double d = 0.0;
        constexpr over_aligned o{};

        static_assert(alignment::of_val(i) == alignment::of<int>());
        EXPECT_EQ(alignment::of_val(i), alignment::of<int>());
        EXPECT_EQ(alignment::of_val(d), alignment::of<double>());
        EXPECT_EQ(alignment::of_val(o), alignment::of<over_aligned>());
    }

    TEST_F(static_method_tests, of_val_accepts_temporaries) {
        static_assert(alignment::of_val(5) == alignment::of<int>());
        static_assert(alignment::of_val(over_aligned{}) == alignment::of<over_aligned>());

        EXPECT_EQ(alignment::of_val(5.0), alignment::of<double>());
    }

    TEST_F(static_method_tests, of_val_uses_static_type) {
        // C++ doesn't expose a dynamic type's alignment, so a derived
        // object seen through a base reference reports the base's.
        const polymorphic_derived derived{};
        const polymorphic_base& base = derived;

        EXPECT_EQ(alignment::of_val(base), alignment::of<polymorphic_base>());
        EXPECT_EQ(alignment::of_val(derived).value(), 32U);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, signatures) {
        const alignment align;

        static_assert(std::is_same_v<decltype(align.value()), std::size_t>);
        static_assert(std::is_same_v<decltype(align.align_val()), std::align_val_t>);
        static_assert(std::is_same_v<decltype(align.log2()), std::size_t>);
        static_assert(std::is_same_v<decltype(align.mask()), std::size_t>);

        static_assert(noexcept(align.value()));
        static_assert(noexcept(align.align_val()));
        static_assert(noexcept(align.log2()));
        static_assert(noexcept(align.mask()));

        SUCCEED();
    }

    TEST_F(method_tests, value) {
        static_assert(alignment().value() == 1);

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(make(power).value(), power);
        }
    }

    TEST_F(method_tests, value_is_never_zero) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_NE(make(power).value(), 0U);
        }
    }

    TEST_F(method_tests, align_val) {
        static_assert(alignment().align_val() == std::align_val_t{1});

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(make(power).align_val(), std::align_val_t{power});
        }
    }

    TEST_F(method_tests, align_val_agrees_with_value) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const alignment align = make(power);
            EXPECT_EQ(static_cast<std::size_t>(align.align_val()), align.value());
        }
    }

    TEST_F(method_tests, log2) {
        static_assert(alignment().log2() == 0);
        static_assert(make(1024).log2() == 10);

        for (std::size_t i = 0; i < powers_of_two.size(); ++i) {
            SCOPED_TRACE(i);
            EXPECT_EQ(make(powers_of_two[i]).log2(), i);
        }
    }

    TEST_F(method_tests, log2_round_trips) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(std::size_t{1} << make(power).log2(), power);
        }
    }

    TEST_F(method_tests, mask) {
        static_assert(alignment().mask() == ~std::size_t{0});
        static_assert(make(8).mask() == ~std::size_t{7});

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(make(power).mask(), ~(power - 1));
        }
    }

    TEST_F(method_tests, mask_clears_exactly_the_low_bits) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const std::size_t mask = make(power).mask();

            // The alignment's own bit, and every bit above it, is kept.
            EXPECT_EQ(mask & power, power);
            // The number of cleared low bits equals log2.
            EXPECT_EQ(
                static_cast<std::size_t>(std::countr_zero(mask)),
                make(power).log2()
            );
        }
    }

    TEST_F(method_tests, mask_rounds_down_to_a_multiple) {
        constexpr std::array samples{
            std::size_t{0},
            std::size_t{1},
            std::size_t{4095},
            std::size_t{4096},
            std::size_t{123'456'789},
            std::numeric_limits<std::size_t>::max(),
        };

        for (const std::size_t power : powers_of_two) {
            const std::size_t mask = make(power).mask();
            for (const std::size_t x : samples) {
                SCOPED_TRACE(::testing::Message() << "power=" << power << " x=" << x);
                const std::size_t rounded = x & mask;
                EXPECT_EQ(rounded % power, 0U);
                EXPECT_LE(rounded, x);
                EXPECT_LT(x - rounded, power);
            }
        }
    }

    TEST_F(method_tests, methods_work_in_constant_expressions) {
        static_assert([] {
            for (std::size_t i = 0; i < powers_of_two.size(); ++i) {
                const alignment align = make(powers_of_two[i]);
                if (align.value() != powers_of_two[i]) return false;
                if (align.align_val() != std::align_val_t{powers_of_two[i]}) return false;
                if (align.log2() != i) return false;
                if (align.mask() != ~(powers_of_two[i] - 1)) return false;
            }
            return true;
        }());

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment) {
        static_assert(std::is_copy_assignable_v<alignment>);
        static_assert(std::is_trivially_copy_assignable_v<alignment>);
        static_assert(std::is_nothrow_copy_assignable_v<alignment>);

        SUCCEED();
    }

    TEST_F(operator_tests, copy_assignment_preserves_value) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const alignment original = make(power);

            alignment assigned;
            assigned = original;
            EXPECT_EQ(assigned, original);
        }
    }

    TEST_F(operator_tests, copy_assignment_returns_self) {
        alignment target;
        const alignment source = make(8);

        static_assert(std::is_same_v<decltype(target = source), alignment&>);
        EXPECT_EQ(&(target = source), &target);
    }

    TEST_F(operator_tests, move_assignment) {
        static_assert(std::is_move_assignable_v<alignment>);
        static_assert(std::is_trivially_move_assignable_v<alignment>);
        static_assert(std::is_nothrow_move_assignable_v<alignment>);

        SUCCEED();
    }

    TEST_F(operator_tests, move_assignment_preserves_value) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            alignment source = make(power);

            alignment assigned;
            assigned = std::move(source);
            EXPECT_EQ(assigned.value(), power);
        }
    }

    TEST_F(operator_tests, move_assignment_returns_self) {
        alignment target;
        alignment source = make(8);

        static_assert(std::is_same_v<decltype(target = std::move(source)), alignment&>);
        EXPECT_EQ(&(target = std::move(source)), &target);
    }

    TEST_F(operator_tests, self_assignment) {
        alignment align = make(128);
        alignment& ref = align;  // avoids -Wself-assign

        align = ref;
        EXPECT_EQ(align.value(), 128U);

        align = std::move(ref);
        EXPECT_EQ(align.value(), 128U);
    }

    TEST_F(operator_tests, swap) {
        alignment a = make(4);
        alignment b = make(256);

        std::swap(a, b);
        EXPECT_EQ(a.value(), 256U);
        EXPECT_EQ(b.value(), 4U);

        std::ranges::swap(a, b);
        EXPECT_EQ(a.value(), 4U);
        EXPECT_EQ(b.value(), 256U);
    }

    TEST_F(operator_tests, conversions_are_noexcept) {
        const alignment align;
        static_assert(noexcept(static_cast<std::size_t>(align)));
        static_assert(noexcept(static_cast<std::align_val_t>(align)));

        SUCCEED();
    }

    TEST_F(operator_tests, explicit_conversion_to_size_t) {
        static_assert(static_cast<std::size_t>(make(16)) == 16);

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(static_cast<std::size_t>(make(power)), power);
            EXPECT_EQ(static_cast<std::size_t>(make(power)), make(power).value());
        }
    }

    TEST_F(operator_tests, explicit_conversion_to_align_val_t) {
        static_assert(static_cast<std::align_val_t>(make(16)) == std::align_val_t{16});

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(static_cast<std::align_val_t>(make(power)), std::align_val_t{power});
            EXPECT_EQ(static_cast<std::align_val_t>(make(power)), make(power).align_val());
        }
    }

    TEST_F(operator_tests, comparisons_are_noexcept) {
        const alignment a;
        const alignment b;

        static_assert(noexcept(a == b));
        static_assert(noexcept(a != b));
        static_assert(noexcept(a <=> b));
        static_assert(noexcept(a < b));
        static_assert(noexcept(a <= b));
        static_assert(noexcept(a > b));
        static_assert(noexcept(a >= b));

        SUCCEED();
    }

    TEST_F(operator_tests, equality) {
        for (std::size_t i = 0; i < powers_of_two.size(); ++i) {
            for (std::size_t j = 0; j < powers_of_two.size(); ++j) {
                SCOPED_TRACE(::testing::Message() << "i=" << i << " j=" << j);
                const alignment a = make(powers_of_two[i]);
                const alignment b = make(powers_of_two[j]);
                EXPECT_EQ(a == b, i == j);
                EXPECT_EQ(a != b, i != j);
                EXPECT_EQ(a == b, b == a);
            }
        }
    }

    TEST_F(operator_tests, three_way_comparison_matches_value_ordering) {
        static_assert(std::is_same_v<
            decltype(alignment() <=> alignment()),
            std::strong_ordering
        >);

        for (std::size_t i = 0; i < powers_of_two.size(); ++i) {
            for (std::size_t j = 0; j < powers_of_two.size(); ++j) {
                SCOPED_TRACE(::testing::Message() << "i=" << i << " j=" << j);
                const alignment a = make(powers_of_two[i]);
                const alignment b = make(powers_of_two[j]);
                EXPECT_EQ(a <=> b, i <=> j);
                EXPECT_EQ(a < b, i < j);
                EXPECT_EQ(a <= b, i <= j);
                EXPECT_EQ(a > b, i > j);
                EXPECT_EQ(a >= b, i >= j);
            }
        }
    }

    TEST_F(operator_tests, comparisons_work_in_constant_expressions) {
        static_assert(make(4) == make(4));
        static_assert(make(4) != make(8));
        static_assert(make(4) < make(8));
        static_assert((make(8) <=> make(4)) == std::strong_ordering::greater);
        static_assert((make(8) <=> make(8)) == std::strong_ordering::equal);

        SUCCEED();
    }

    TEST_F(operator_tests, std_max_and_min) {
        EXPECT_EQ(std::max(make(4), make(16)), make(16));
        EXPECT_EQ(std::min(make(4), make(16)), make(4));
        EXPECT_EQ(
            std::ranges::max(powers_of_two | std::views::transform(make)),
            make(powers_of_two.back())
        );
        EXPECT_EQ(
            std::ranges::min(powers_of_two | std::views::transform(make)),
            alignment()
        );
    }

    TEST_F(operator_tests, sorts_by_value) {
        std::array<alignment, powers_of_two.size()> alignments{};
        std::ranges::transform(powers_of_two | std::views::reverse, alignments.begin(), make);

        std::ranges::sort(alignments);

        EXPECT_TRUE(std::ranges::equal(
            alignments,
            powers_of_two | std::views::transform(make)
        ));
    }

    TEST_F(operator_tests, usable_with_operator_new) {
        for (const std::size_t power : {std::size_t{1}, std::size_t{16}, std::size_t{64},
                                        std::size_t{256}, std::size_t{4096}}) {
            SCOPED_TRACE(power);
            const alignment align = make(power);
            constexpr std::size_t size = 100;

            void* ptr = ::operator new(size, static_cast<std::align_val_t>(align));
            ASSERT_NE(ptr, nullptr);
            EXPECT_EQ(reinterpret_cast<std::uintptr_t>(ptr) & ~align.mask(), 0U);
            ::operator delete(ptr, size, align.align_val());
        }
    }

    // ── Hash Tests ──────────────────────────────────────────────────────────
    TEST_F(hash_tests, traits) {
        static_assert(std::is_default_constructible_v<std::hash<alignment>>);
        static_assert(std::is_copy_constructible_v<std::hash<alignment>>);
        static_assert(std::is_nothrow_invocable_r_v<
            std::size_t,
            const std::hash<alignment>&,
            alignment
        >);
        static_assert(std::is_same_v<
            std::invoke_result_t<const std::hash<alignment>&, alignment>,
            std::size_t
        >);

        SUCCEED();
    }

    TEST_F(hash_tests, matches_hash_of_value) {
        const std::hash<alignment> hasher;
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(hasher(make(power)), std::hash<std::size_t>{}(power));
        }
    }

    TEST_F(hash_tests, equal_alignments_hash_equal) {
        const std::hash<alignment> hasher;
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(hasher(make(power)), hasher(make(power)));
            EXPECT_EQ(
                hasher(make(power)),
                hasher(*alignment::construct(std::align_val_t{power}))
            );
        }
    }

    TEST_F(hash_tests, is_deterministic_across_hasher_instances) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(
                std::hash<alignment>{}(make(power)),
                std::hash<alignment>{}(make(power))
            );
        }
    }

    TEST_F(hash_tests, works_in_unordered_containers) {
        std::unordered_set<alignment> set{
            alignment::of<int>(),
            alignment::of<int>(),
            alignment::of<char>(),
            alignment(),
            make(64),
        };

        EXPECT_EQ(set.size(), alignment::of<int>() == alignment::of<char>() ? 2U : 3U);
        EXPECT_TRUE(set.contains(make(64)));
        EXPECT_TRUE(set.contains(make(1)));
        EXPECT_FALSE(set.contains(make(128)));

        for (const std::size_t power : powers_of_two) {
            set.insert(make(power));
        }
        EXPECT_EQ(set.size(), powers_of_two.size());

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(set.erase(make(power)), 1U);
        }
        EXPECT_TRUE(set.empty());
    }
} // namespace memory::alignment_tests
