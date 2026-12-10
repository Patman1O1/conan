// ISO C Includes
#include <cstddef>
#include <cstdint>

// ISO C++ Includes
#include <array>
#include <bit>
#include <concepts>
#include <expected>
#include <limits>
#include <memory>
#include <optional>
#include <ostream>
#include <type_traits>
#include <typeinfo>
#include <utility>

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <memory/alignment.hpp>
#include <memory/layout.hpp>

namespace memory {
    // GoogleTest finds this through ADL and uses it in failure messages.
    // ADL only searches the namespace `layout` is declared in, so this has
    // to be in `memory`, not `memory::layout_tests`. `static` keeps it
    // local to this file.
    static void PrintTo(const layout& value, std::ostream* os) {
        *os << "layout{size=" << value.size()
            << ", align=" << value.get_alignment().value() << '}';
    }
} // namespace memory

namespace memory::layout_tests {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class trait_tests : public ::testing::Test {};

        class constructor_tests : public ::testing::Test {};

        class destructor_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class static_method_tests : public ::testing::Test {};

        class method_tests : public ::testing::Test {};

        // ── Constants ───────────────────────────────────────────────────────
        constexpr std::size_t max_size = static_cast<std::size_t>(
            std::numeric_limits<std::ptrdiff_t>::max()
        );

        constexpr std::size_t size_max =
            std::numeric_limits<std::size_t>::max();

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

        // ── Functions ───────────────────────────────────────────────────────
        constexpr auto align(const std::size_t value) -> alignment {
            return alignment::construct(value).value();
        }

        // The largest valid size for `a`: the largest multiple of `a`
        // that is <= max_size, which is max_size - (a - 1).
        constexpr auto max_size_for(const alignment a) -> std::size_t {
            return max_size - (a.value() - 1);
        }

        constexpr auto make(
            const std::size_t size,
            const std::size_t alignment_value
        ) -> layout {
            return layout::from_size_align(
                size,
                align(alignment_value)
            ).value();
        }

        // Built from sizeof/alignof directly, so tests of other methods
        // don't depend on layout::of<T>() being correct.
        template<typename T>
        constexpr auto layout_for() -> layout {
            return make(sizeof(T), alignof(T));
        }

        constexpr auto round_up(
            const std::size_t value,
            const std::size_t alignment_value
        ) -> std::size_t {
            return (value + alignment_value - 1) & ~(alignment_value - 1);
        }

        // For static_assert: true if `result` failed with size_overflow.
        template<typename T>
        constexpr auto is_size_overflow(
            const std::expected<T, layout_error>& result
        ) -> bool {
            return !result.has_value() &&
                result.error() == layout_error::size_overflow;
        }

        template<typename T>
        void expect_size_overflow(
            const std::expected<T, layout_error>& result
        ) {
            ASSERT_FALSE(result.has_value());
            EXPECT_EQ(result.error(), layout_error::size_overflow);
        }

        // ── Structs ─────────────────────────────────────────────────────────
        struct empty {};

        struct three_ints { int a, b, c; };

        struct alignas(64) over_aligned { unsigned char bytes[64]; };

        struct mixed {
            char c;
            double d;
            short s;
        };

        template<typename T>
        void expect_of_matches() {
            SCOPED_TRACE(typeid(T).name());
            const layout result = layout::of<T>();
            EXPECT_EQ(result.size(), sizeof(T));
            EXPECT_EQ(result.get_alignment().value(), alignof(T));
        }
    } // namespace


    // ── Trait Tests ─────────────────────────────────────────────────────────
    TEST_F(trait_tests, size_is_size_plus_alignment) {
        static_assert(
            sizeof(layout) == sizeof(std::size_t) + sizeof(alignment)
        );

        SUCCEED();
    }

    TEST_F(trait_tests, is_trivially_copyable) {
        static_assert(std::is_trivially_copyable_v<layout>);

        SUCCEED();
    }

    TEST_F(trait_tests, is_not_an_aggregate) {
        // An aggregate could be brace-initialized with any size, which
        // would bypass from_size_align().
        static_assert(!std::is_aggregate_v<layout>);

        SUCCEED();
    }

    TEST_F(trait_tests, private_constructor_is_inaccessible) {
        static_assert(!std::is_constructible_v<layout, std::size_t, alignment>);
        static_assert(
            !std::is_constructible_v<layout, std::size_t, std::size_t>
        );
        static_assert(!std::is_constructible_v<layout, std::size_t>);

        SUCCEED();
    }

    TEST_F(trait_tests, is_equality_comparable) {
        static_assert(std::equality_comparable<layout>);
        static_assert(std::copyable<layout>);

        SUCCEED();
    }

    TEST_F(trait_tests, is_nothrow_swappable) {
        static_assert(std::is_nothrow_swappable_v<layout>);

        SUCCEED();
    }

    // ── Constructor Tests ───────────────────────────────────────────────────
    TEST_F(constructor_tests, default_constructor_is_not_constructible) {
        static_assert(!std::is_default_constructible_v<layout>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor) {
        static_assert(std::is_copy_constructible_v<layout>);
        static_assert(std::is_trivially_copy_constructible_v<layout>);
        static_assert(std::is_nothrow_copy_constructible_v<layout>);

        SUCCEED();
    }

    TEST_F(constructor_tests, copy_constructor_preserves_value) {
        static_assert([] {
            const layout original = make(24, 8);
            const layout copy(original);
            return copy == original;
        }());

        const layout original = make(100, 16);
        const layout copy(original);
        EXPECT_EQ(copy, original);
        EXPECT_EQ(copy.size(), 100U);
        EXPECT_EQ(copy.get_alignment(), align(16));
    }

    TEST_F(constructor_tests, move_constructor) {
        static_assert(std::is_move_constructible_v<layout>);
        static_assert(std::is_trivially_move_constructible_v<layout>);
        static_assert(std::is_nothrow_move_constructible_v<layout>);

        SUCCEED();
    }

    TEST_F(constructor_tests, move_constructor_preserves_value) {
        layout source = make(100, 16);
        const layout moved(std::move(source));
        EXPECT_EQ(moved.size(), 100U);
        EXPECT_EQ(moved.get_alignment(), align(16));
    }

    // ── Destructor Tests ────────────────────────────────────────────────────
    TEST_F(destructor_tests, is_destructible) {
        static_assert(std::is_destructible_v<layout>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_trivial) {
        static_assert(std::is_trivially_destructible_v<layout>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_nothrow) {
        static_assert(std::is_nothrow_destructible_v<layout>);

        SUCCEED();
    }

    TEST_F(destructor_tests, is_usable_in_constant_expressions) {
        static_assert([] {
            std::optional<layout> value = make(16, 8);
            value.reset();
            return !value.has_value();
        }());

        static_assert([] {
            std::allocator<layout> allocator;
            layout* ptr = allocator.allocate(1);
            std::construct_at(ptr, make(32, 4));
            const bool ok = ptr->size() == 32;
            std::destroy_at(ptr);
            allocator.deallocate(ptr, 1);
            return ok;
        }());

        SUCCEED();
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, copy_assignment) {
        static_assert(std::is_copy_assignable_v<layout>);
        static_assert(std::is_trivially_copy_assignable_v<layout>);
        static_assert(std::is_nothrow_copy_assignable_v<layout>);

        layout target = make(1, 1);
        const layout source = make(48, 16);
        EXPECT_EQ(&(target = source), &target);
        EXPECT_EQ(target, source);
    }

    TEST_F(operator_tests, move_assignment) {
        static_assert(std::is_move_assignable_v<layout>);
        static_assert(std::is_trivially_move_assignable_v<layout>);
        static_assert(std::is_nothrow_move_assignable_v<layout>);

        layout target = make(1, 1);
        layout source = make(48, 16);
        EXPECT_EQ(&(target = std::move(source)), &target);
        EXPECT_EQ(target, make(48, 16));
    }

    TEST_F(operator_tests, equality_signature) {
        const layout value = make(8, 8);
        static_assert(std::is_same_v<decltype(value == value), bool>);
        static_assert(noexcept(value == value));
        static_assert(noexcept(value != value));

        SUCCEED();
    }

    TEST_F(operator_tests, equal_when_size_and_alignment_match) {
        static_assert(make(8, 4) == make(8, 4));

        EXPECT_EQ(make(0, 1), make(0, 1));
        EXPECT_EQ(make(24, 8), make(24, 8));
        EXPECT_EQ(make(max_size, 1), make(max_size, 1));
    }

    TEST_F(operator_tests, not_equal_when_size_differs) {
        static_assert(make(8, 4) != make(12, 4));

        EXPECT_NE(make(0, 8), make(8, 8));
        EXPECT_NE(make(8, 8), make(16, 8));
    }

    TEST_F(operator_tests, not_equal_when_alignment_differs) {
        static_assert(make(8, 4) != make(8, 8));

        EXPECT_NE(make(0, 1), make(0, 2));
        EXPECT_NE(make(64, 8), make(64, 64));
    }

    TEST_F(operator_tests, equality_is_symmetric) {
        const std::array layouts{
            make(0, 1),
            make(0, 8),
            make(8, 8),
            make(8, 4),
            make(24, 8),
            make(64, 64),
        };

        for (const layout& a : layouts) {
            for (const layout& b : layouts) {
                EXPECT_EQ(a == b, b == a);
                EXPECT_EQ(a != b, !(a == b));
            }
        }
    }

    // ── Static Method Tests ─────────────────────────────────────────────────
    TEST_F(static_method_tests, from_size_align_signature) {
        static_assert(std::is_same_v<
            decltype(layout::from_size_align(std::size_t{0}, alignment())),
            std::expected<layout, layout_error>
        >);
        static_assert(noexcept(
            layout::from_size_align(std::size_t{0}, alignment())
        ));

        SUCCEED();
    }

    TEST_F(static_method_tests, from_size_align_preserves_inputs) {
        static_assert(layout::from_size_align(24, align(8))->size() == 24);
        static_assert(
            layout::from_size_align(24, align(8))->get_alignment() == align(8)
        );

        for (const std::size_t power : powers_of_two) {
            for (
                const std::size_t size :
                {std::size_t{0}, std::size_t{1}, std::size_t{3}, power}
            ) {
                SCOPED_TRACE(
                    ::testing::Message()
                        << "size=" << size << " align=" << power
                );
                const auto result = layout::from_size_align(size, align(power));
                if (size > max_size_for(align(power))) {
                    continue;  // tested separately
                }
                ASSERT_TRUE(result.has_value());
                EXPECT_EQ(result->size(), size);
                EXPECT_EQ(result->get_alignment(), align(power));
            }
        }
    }

    TEST_F(static_method_tests, from_size_align_accepts_zero_size) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const auto result = layout::from_size_align(0, align(power));
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->size(), 0U);
        }
    }

    TEST_F(
        static_method_tests,
        from_size_align_accepts_the_largest_valid_size
    ) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const std::size_t size = max_size_for(align(power));
            const auto result = layout::from_size_align(size, align(power));
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->size(), size);
            EXPECT_LE(round_up(size, power), max_size);
        }
    }

    TEST_F(
        static_method_tests,
        from_size_align_rejects_one_past_the_largest_valid_size
    ) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            expect_size_overflow(
                layout::from_size_align(
                    max_size_for(align(power)) + 1,
                    align(power)
                )
            );
        }
    }

    TEST_F(static_method_tests, from_size_align_rejects_size_max) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            expect_size_overflow(
                layout::from_size_align(size_max, align(power))
            );
        }
    }

    TEST_F(static_method_tests, from_size_align_errors_are_constexpr) {
        static_assert(is_size_overflow(
            layout::from_size_align(max_size_for(align(8)) + 1, align(8))
        ));
        static_assert(is_size_overflow(
            layout::from_size_align(max_size + 1, alignment())
        ));
        static_assert(is_size_overflow(
            layout::from_size_align(size_max, alignment())
        ));

        SUCCEED();
    }

    TEST_F(static_method_tests, from_size_align_unchecked_signature) {
        static_assert(std::is_same_v<
            decltype(layout::from_size_align_unchecked(
                std::size_t{0},
                alignment()
            )),
            layout
        >);
        static_assert(noexcept(
            layout::from_size_align_unchecked(std::size_t{0}, alignment())
        ));

        SUCCEED();
    }

    TEST_F(static_method_tests, from_size_align_unchecked_agrees_with_checked) {
        static_assert(
            layout::from_size_align_unchecked(24, align(8)) == make(24, 8)
        );

        for (const std::size_t power : powers_of_two) {
            for (
                const std::size_t size :
                {std::size_t{0}, std::size_t{1}, max_size_for(align(power))}
            ) {
                // Skip invalid inputs, e.g. size 1 with alignment 2^63.
                if (size > max_size_for(align(power))) {
                    continue;
                }
                SCOPED_TRACE(
                    ::testing::Message()
                        << "size=" << size << " align=" << power
                );
                EXPECT_EQ(
                    layout::from_size_align_unchecked(size, align(power)),
                    layout::from_size_align(size, align(power)).value()
                );
            }
        }
    }

    TEST_F(static_method_tests, of_signature) {
        static_assert(std::is_same_v<decltype(layout::of<int>()), layout>);
        static_assert(noexcept(layout::of<int>()));

        SUCCEED();
    }

    TEST_F(static_method_tests, of_matches_sizeof_and_alignof) {
        expect_of_matches<char>();
        expect_of_matches<short>();
        expect_of_matches<int>();
        expect_of_matches<long long>();
        expect_of_matches<double>();
        expect_of_matches<long double>();
        expect_of_matches<void*>();
        expect_of_matches<std::max_align_t>();
    }

    TEST_F(static_method_tests, of_uses_alignof_not_sizeof) {
        // In each of these types, sizeof and alignof differ.
        expect_of_matches<empty>();
        expect_of_matches<char[3]>();
        expect_of_matches<int[5]>();
        expect_of_matches<three_ints>();
        expect_of_matches<mixed>();
        expect_of_matches<over_aligned[2]>();
    }

    TEST_F(static_method_tests, of_respects_alignas) {
        expect_of_matches<over_aligned>();
    }

    TEST_F(static_method_tests, of_always_has_a_valid_alignment) {
        EXPECT_TRUE(std::has_single_bit(
            layout::of<char[3]>().get_alignment().value()
        ));
        EXPECT_TRUE(std::has_single_bit(
            layout::of<three_ints>().get_alignment().value()
        ));
        EXPECT_TRUE(std::has_single_bit(
            layout::of<mixed>().get_alignment().value()
        ));
    }

    TEST_F(static_method_tests, of_ignores_cv_qualifiers) {
        EXPECT_EQ(layout::of<const three_ints>(), layout::of<three_ints>());
        EXPECT_EQ(layout::of<volatile double>(), layout::of<double>());
    }

    TEST_F(static_method_tests, array_signature) {
        static_assert(std::is_same_v<
            decltype(layout::array<int>(1)),
            std::expected<layout, layout_error>
        >);
        static_assert(noexcept(layout::array<int>(1)));

        SUCCEED();
    }

    TEST_F(static_method_tests, array_of_zero_elements) {
        static_assert(layout::array<int>(0)->size() == 0);

        EXPECT_EQ(layout::array<int>(0).value(), make(0, alignof(int)));
        EXPECT_EQ(layout::array<over_aligned>(0).value(), make(0, 64));
        EXPECT_EQ(
            layout::array<three_ints>(0).value(),
            make(0, alignof(three_ints))
        );
    }

    TEST_F(static_method_tests, array_of_one_element_matches_the_type) {
        EXPECT_EQ(layout::array<char>(1).value(), layout_for<char>());
        EXPECT_EQ(layout::array<int>(1).value(), layout_for<int>());
        EXPECT_EQ(
            layout::array<three_ints>(1).value(),
            layout_for<three_ints>()
        );
        EXPECT_EQ(
            layout::array<over_aligned>(1).value(),
            layout_for<over_aligned>()
        );
    }

    TEST_F(static_method_tests, array_of_n_elements_matches_a_c_array) {
        static_assert(layout::array<int>(5)->size() == sizeof(int[5]));

        EXPECT_EQ(layout::array<char>(3).value(), layout_for<char[3]>());
        EXPECT_EQ(layout::array<int>(5).value(), layout_for<int[5]>());
        EXPECT_EQ(
            layout::array<three_ints>(7).value(),
            layout_for<three_ints[7]>()
        );
        EXPECT_EQ(
            layout::array<over_aligned>(2).value(),
            layout_for<over_aligned[2]>()
        );
    }

    TEST_F(static_method_tests, array_matches_repeat) {
        for (
            const std::size_t n :
            {
                std::size_t{0},
                std::size_t{1},
                std::size_t{2},
                std::size_t{1000}
            }
        ) {
            SCOPED_TRACE(n);
            EXPECT_EQ(
                layout::array<int>(n).value(),
                layout_for<int>().repeat(n)->first
            );
            EXPECT_EQ(
                layout::array<mixed>(n).value(),
                layout_for<mixed>().repeat(n)->first
            );
            EXPECT_EQ(
                layout::array<over_aligned>(n).value(),
                layout_for<over_aligned>().repeat(n)->first
            );
        }
    }

    TEST_F(static_method_tests, array_accepts_the_largest_valid_count) {
        const auto check = []<typename T>() {
            SCOPED_TRACE(typeid(T).name());
            const std::size_t count =
                max_size_for(align(alignof(T))) / sizeof(T);
            const auto result = layout::array<T>(count);
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->size(), count * sizeof(T));
        };

        check.operator()<char>();
        check.operator()<int>();
        check.operator()<three_ints>();
        check.operator()<over_aligned>();
    }

    TEST_F(
        static_method_tests,
        array_rejects_one_past_the_largest_valid_count
    ) {
        const auto check = []<typename T>() {
            SCOPED_TRACE(typeid(T).name());
            const std::size_t count =
                max_size_for(align(alignof(T))) / sizeof(T);
            expect_size_overflow(layout::array<T>(count + 1));
        };

        check.operator()<char>();
        check.operator()<int>();
        check.operator()<three_ints>();
        check.operator()<over_aligned>();
    }

    TEST_F(static_method_tests, array_rejects_size_max) {
        expect_size_overflow(layout::array<char>(size_max));
        expect_size_overflow(layout::array<int>(size_max));
        expect_size_overflow(layout::array<over_aligned>(size_max));
    }

    TEST_F(static_method_tests, array_errors_are_constexpr) {
        static_assert(is_size_overflow(layout::array<char>(max_size + 1)));
        static_assert(is_size_overflow(layout::array<int>(size_max)));
        static_assert(is_size_overflow(
            layout::array<over_aligned>(max_size_for(align(64)) / 64 + 1)
        ));

        SUCCEED();
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, signatures) {
        using result = std::expected<layout, layout_error>;
        using result_with_offset = std::expected<
            std::pair<layout, std::size_t>,
            layout_error
        >;

        const layout value = make(8, 8);

        static_assert(std::is_same_v<
            decltype(value.size()),
            std::size_t
        >);
        static_assert(std::is_same_v<
            decltype(value.get_alignment()),
            alignment
        >);
        static_assert(std::is_same_v<
            decltype(value.dangling()),
            std::byte*
        >);
        static_assert(std::is_same_v<
            decltype(value.align_to(alignment())),
            result
        >);
        static_assert(std::is_same_v<
            decltype(value.padding_needed_for(alignment())),
            std::size_t
        >);
        static_assert(std::is_same_v<
            decltype(value.pad_to_align()),
            layout
        >);
        static_assert(std::is_same_v<
            decltype(value.repeat(1)),
            result_with_offset
        >);
        static_assert(std::is_same_v<
            decltype(value.extend(value)),
            result_with_offset
        >);
        static_assert(std::is_same_v<
            decltype(value.repeat_packed(1)),
            result
        >);
        static_assert(std::is_same_v<
            decltype(value.extend_packed(value)),
            result
        >);

        static_assert(noexcept(value.size()));
        static_assert(noexcept(value.get_alignment()));
        static_assert(noexcept(value.dangling()));
        static_assert(noexcept(value.align_to(alignment())));
        static_assert(noexcept(value.padding_needed_for(alignment())));
        static_assert(noexcept(value.pad_to_align()));
        static_assert(noexcept(value.repeat(1)));
        static_assert(noexcept(value.extend(value)));
        static_assert(noexcept(value.repeat_packed(1)));
        static_assert(noexcept(value.extend_packed(value)));

        SUCCEED();
    }

    TEST_F(method_tests, size_and_get_alignment) {
        static_assert(make(24, 8).size() == 24);
        static_assert(make(24, 8).get_alignment() == align(8));

        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const layout value = make(0, power);
            EXPECT_EQ(value.size(), 0U);
            EXPECT_EQ(value.get_alignment().value(), power);
        }
    }

    // ── dangling ────────────────────────────────────────────────────────────
    TEST_F(method_tests, dangling_is_non_null_and_aligned) {
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const std::byte* ptr = make(0, power).dangling();
            ASSERT_NE(ptr, nullptr);
            EXPECT_EQ(reinterpret_cast<std::uintptr_t>(ptr) % power, 0U);
        }
    }

    TEST_F(method_tests, dangling_address_is_the_alignment) {
        // Same as Rust: the address equals the alignment.
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            EXPECT_EQ(
                reinterpret_cast<std::uintptr_t>(make(0, power).dangling()),
                power
            );
        }
    }

    // ── align_to ────────────────────────────────────────────────────────────
    TEST_F(method_tests, align_to_raises_alignment) {
        static_assert(
            make(8, 4).align_to(align(16))->get_alignment() == align(16)
        );

        EXPECT_EQ(make(8, 4).align_to(align(16)).value(), make(8, 16));
        EXPECT_EQ(make(0, 1).align_to(align(4096)).value(), make(0, 4096));
    }

    TEST_F(method_tests, align_to_never_lowers_alignment) {
        EXPECT_EQ(make(8, 16).align_to(align(4)).value(), make(8, 16));
        EXPECT_EQ(make(8, 16).align_to(align(16)).value(), make(8, 16));
        EXPECT_EQ(make(8, 16).align_to(alignment()).value(), make(8, 16));
    }

    TEST_F(method_tests, align_to_keeps_size_and_adds_no_padding) {
        // Unlike pad_to_align, align_to changes only the alignment.
        EXPECT_EQ(make(5, 1).align_to(align(8))->size(), 5U);
        EXPECT_EQ(make(3, 2).align_to(align(64))->size(), 3U);
    }

    TEST_F(method_tests, align_to_rejects_alignments_the_size_cannot_reach) {
        // max_size bytes fit with alignment 1 but not 2: rounding up would
        // exceed max_size.
        expect_size_overflow(make(max_size, 1).align_to(align(2)));

        for (const std::size_t power : powers_of_two) {
            if (power == powers_of_two.back()) {
                continue;
            }
            SCOPED_TRACE(power);
            const layout largest = make(max_size_for(align(power)), power);
            expect_size_overflow(largest.align_to(align(power * 2)));
            EXPECT_TRUE(largest.align_to(align(power)).has_value());
        }
    }

    // ── padding_needed_for ──────────────────────────────────────────────────
    TEST_F(method_tests, padding_needed_for_examples) {
        static_assert(make(5, 4).padding_needed_for(align(8)) == 3);

        EXPECT_EQ(make(0, 1).padding_needed_for(align(64)), 0U);
        EXPECT_EQ(make(1, 1).padding_needed_for(align(64)), 63U);
        EXPECT_EQ(make(8, 4).padding_needed_for(align(4)), 0U);
        EXPECT_EQ(make(8, 4).padding_needed_for(align(16)), 8U);
        EXPECT_EQ(make(64, 64).padding_needed_for(alignment()), 0U);
    }

    TEST_F(method_tests, padding_needed_for_reaches_the_next_multiple) {
        for (std::size_t size = 0; size <= 300; ++size) {
            for (std::size_t power = 1; power <= 256; power *= 2) {
                SCOPED_TRACE(
                    ::testing::Message()
                        << "size=" << size << " align=" << power
                );
                const std::size_t padding =
                    make(size, 1).padding_needed_for(align(power));
                EXPECT_EQ((size + padding) % power, 0U);
                EXPECT_LT(padding, power);
            }
        }
    }

    TEST_F(method_tests, padding_needed_for_does_not_depend_on_own_alignment) {
        for (
            const std::size_t own :
            {std::size_t{1}, std::size_t{2}, std::size_t{8}}
        ) {
            SCOPED_TRACE(own);
            EXPECT_EQ(make(24, own).padding_needed_for(align(16)), 8U);
        }
    }

    // ── pad_to_align ────────────────────────────────────────────────────────
    TEST_F(method_tests, pad_to_align_examples) {
        static_assert(make(5, 4).pad_to_align() == make(8, 4));

        EXPECT_EQ(make(0, 8).pad_to_align(), make(0, 8));
        EXPECT_EQ(make(1, 8).pad_to_align(), make(8, 8));
        EXPECT_EQ(make(8, 8).pad_to_align(), make(8, 8));
        EXPECT_EQ(make(9, 8).pad_to_align(), make(16, 8));
        EXPECT_EQ(make(13, 1).pad_to_align(), make(13, 1));
    }

    TEST_F(method_tests, pad_to_align_is_idempotent) {
        for (
            const std::size_t size :
            {std::size_t{0}, std::size_t{1}, std::size_t{7}, std::size_t{100}}
        ) {
            for (std::size_t power = 1; power <= 128; power *= 2) {
                SCOPED_TRACE(
                    ::testing::Message()
                        << "size=" << size << " align=" << power
                );
                const layout once = make(size, power).pad_to_align();
                EXPECT_EQ(once.pad_to_align(), once);
                EXPECT_EQ(once.get_alignment(), align(power));
                EXPECT_EQ(once.size() % power, 0U);
            }
        }
    }

    TEST_F(method_tests, pad_to_align_matches_compiler_struct_padding) {
        // The compiler pads a struct's size up to its alignment.
        EXPECT_EQ(
            make(
                offsetof(mixed, s) + sizeof(short),
                alignof(mixed)
            ).pad_to_align(),
            layout_for<mixed>()
        );
    }

    TEST_F(method_tests, pad_to_align_never_overflows) {
        // The invariant guarantees the largest valid size still rounds up to
        // a value that fits.
        for (const std::size_t power : powers_of_two) {
            SCOPED_TRACE(power);
            const layout padded =
                make(max_size_for(align(power)), power).pad_to_align();
            EXPECT_LE(padded.size(), max_size);
            EXPECT_EQ(padded.size() % power, 0U);
            EXPECT_GE(padded.size(), max_size_for(align(power)));
        }
    }

    // ── repeat ──────────────────────────────────────────────────────────────
    TEST_F(method_tests, repeat_examples) {
        static_assert(make(5, 4).repeat(3)->first == make(24, 4));
        static_assert(make(5, 4).repeat(3)->second == 8);

        const auto result = make(5, 4).repeat(3);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->first, make(24, 4));
        EXPECT_EQ(result->second, 8U);
    }

    TEST_F(method_tests, repeat_stride_is_the_padded_size) {
        for (
            const std::size_t size :
            {
                std::size_t{0},
                std::size_t{1},
                std::size_t{5},
                std::size_t{8},
                std::size_t{13}
            }
        ) {
            for (std::size_t power = 1; power <= 64; power *= 2) {
                SCOPED_TRACE(
                    ::testing::Message()
                        << "size=" << size << " align=" << power
                );
                const layout value = make(size, power);
                const auto result = value.repeat(4);
                ASSERT_TRUE(result.has_value());
                EXPECT_EQ(result->second, value.pad_to_align().size());
                EXPECT_EQ(result->first.size(), result->second * 4);
                EXPECT_EQ(result->first.get_alignment(), value.get_alignment());
            }
        }
    }

    TEST_F(method_tests, repeat_zero_times) {
        const auto result = make(5, 4).repeat(0);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->first, make(0, 4));
        EXPECT_EQ(result->second, 8U);
    }

    TEST_F(method_tests, repeat_once_includes_trailing_padding) {
        const auto result = make(5, 4).repeat(1);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->first, make(5, 4).pad_to_align());
    }

    TEST_F(method_tests, repeat_zero_sized_any_number_of_times) {
        const auto result = make(0, 8).repeat(size_max);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->first, make(0, 8));
        EXPECT_EQ(result->second, 0U);
    }

    TEST_F(method_tests, repeat_accepts_the_largest_valid_count) {
        const layout value = make(5, 4);  // stride 8
        const std::size_t count = max_size_for(align(4)) / 8;
        const auto result = value.repeat(count);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->first.size(), count * 8);
    }

    TEST_F(method_tests, repeat_rejects_one_past_the_largest_valid_count) {
        const layout value = make(5, 4);  // stride 8
        const std::size_t count = max_size_for(align(4)) / 8;
        expect_size_overflow(value.repeat(count + 1));
        expect_size_overflow(value.repeat(size_max));
    }

    // ── extend ──────────────────────────────────────────────────────────────
    TEST_F(method_tests, extend_rebuilds_a_struct) {
        // struct mixed { char c; double d; short s; }
        const auto first = layout_for<char>().extend(layout_for<double>());
        ASSERT_TRUE(first.has_value());
        const auto second = first->first.extend(layout_for<short>());
        ASSERT_TRUE(second.has_value());

        EXPECT_EQ(first->second, offsetof(mixed, d));
        EXPECT_EQ(second->second, offsetof(mixed, s));
        EXPECT_EQ(second->first.pad_to_align(), layout_for<mixed>());
    }

    TEST_F(method_tests, extend_works_in_constant_expressions) {
        static_assert([] {
            const auto first = layout_for<char>().extend(layout_for<double>());
            const auto second = first->first.extend(layout_for<short>());
            return (
                first->second == offsetof(mixed, d) &&
                second->second == offsetof(mixed, s) &&
                second->first.pad_to_align() == layout_for<mixed>()
            );
        }());

        SUCCEED();
    }

    TEST_F(method_tests, extend_uses_the_larger_alignment) {
        EXPECT_EQ(
            make(1, 1).extend(make(8, 8))->first.get_alignment(),
            align(8)
        );
        EXPECT_EQ(
            make(8, 8).extend(make(1, 1))->first.get_alignment(),
            align(8)
        );
        EXPECT_EQ(
            make(4, 4).extend(make(64, 64))->first.get_alignment(),
            align(64)
        );
    }

    TEST_F(method_tests, extend_does_not_add_trailing_padding) {
        // Rust requires an explicit pad_to_align() afterwards for repr(C).
        const auto result = make(8, 8).extend(make(1, 1));
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->first, make(9, 8));
        EXPECT_EQ(result->second, 8U);
    }

    TEST_F(method_tests, extend_with_zero_sized_layouts) {
        const auto zst_next = make(5, 1).extend(make(0, 8));
        ASSERT_TRUE(zst_next.has_value());
        EXPECT_EQ(zst_next->second, 8U);
        EXPECT_EQ(zst_next->first, make(8, 8));

        const auto zst_self = make(0, 1).extend(make(4, 4));
        ASSERT_TRUE(zst_self.has_value());
        EXPECT_EQ(zst_self->second, 0U);
        EXPECT_EQ(zst_self->first, make(4, 4));
    }

    TEST_F(method_tests, extend_offset_is_aligned_for_next) {
        for (
            const std::size_t size :
            {std::size_t{0}, std::size_t{1}, std::size_t{3}, std::size_t{17}}
        ) {
            for (std::size_t power = 1; power <= 128; power *= 2) {
                SCOPED_TRACE(
                    ::testing::Message()
                        << "size=" << size << " next align=" << power
                );
                const auto result = make(size, 1).extend(make(1, power));
                ASSERT_TRUE(result.has_value());
                EXPECT_EQ(result->second % power, 0U);
                EXPECT_GE(result->second, size);
                EXPECT_LT(result->second - size, power);
            }
        }
    }

    TEST_F(method_tests, extend_accepts_results_up_to_the_limit) {
        // Ends exactly at the largest valid size for alignment 4.
        const std::size_t limit = max_size_for(align(4));
        const auto result = make(limit - 4, 4).extend(layout_for<int>());
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->first.size(), limit);
        EXPECT_EQ(result->second, limit - 4);
    }

    TEST_F(method_tests, extend_rejects_results_past_the_limit) {
        expect_size_overflow(make(max_size, 1).extend(make(1, 1)));
        expect_size_overflow(make(max_size, 1).extend(layout_for<int>()));
        expect_size_overflow(
            make(max_size_for(align(4)), 4).extend(layout_for<int>())
        );
        expect_size_overflow(
            make(1, 1).extend(make(max_size_for(align(8)), 8))
        );
    }

    TEST_F(method_tests, extend_offset_never_wraps_around) {
        // Appending must never report an offset before the end of the
        // existing layout. This builds the largest layouts the header
        // accepts and checks every success it reports.
        const std::array sizes{
            max_size - 1,
            max_size,
            max_size + 1,
            size_max - 64,
            size_max - 1,
            size_max,
        };
        const std::array nexts{
            make(0, 1),
            make(1, 1),
            layout_for<int>(),
            layout_for<double>(),
            make(1, 64),
        };

        for (const std::size_t size : sizes) {
            for (std::size_t power = 1; power <= 64; power *= 2) {
                const auto self = layout::from_size_align(size, align(power));
                if (!self.has_value()) {
                    continue;
                }
                for (const layout& next : nexts) {
                    SCOPED_TRACE(::testing::Message()
                        << "self size=" << size << " align=" << power
                        << " next size=" << next.size()
                        << " align=" << next.get_alignment().value());
                    const auto result = self->extend(next);
                    if (!result.has_value()) {
                        continue;
                    }
                    EXPECT_GE(result->second, self->size());
                    EXPECT_GE(result->first.size(), result->second);
                    EXPECT_GE(result->first.size(), self->size());
                }
            }
        }
    }

    // ── repeat_packed ───────────────────────────────────────────────────────
    TEST_F(method_tests, repeat_packed_examples) {
        static_assert(make(5, 4).repeat_packed(3)->size() == 15);

        EXPECT_EQ(make(5, 4).repeat_packed(3).value(), make(15, 4));
        EXPECT_EQ(make(5, 4).repeat_packed(1).value(), make(5, 4));
        EXPECT_EQ(make(5, 4).repeat_packed(0).value(), make(0, 4));
    }

    TEST_F(method_tests, repeat_packed_adds_no_padding) {
        for (
            const std::size_t size :
            {std::size_t{1}, std::size_t{3}, std::size_t{5}, std::size_t{9}}
        ) {
            SCOPED_TRACE(size);
            const auto result = make(size, 8).repeat_packed(10);
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->size(), size * 10);
            EXPECT_EQ(result->get_alignment(), align(8));
        }
    }

    TEST_F(method_tests, repeat_packed_zero_sized_any_number_of_times) {
        EXPECT_EQ(make(0, 8).repeat_packed(size_max).value(), make(0, 8));
    }

    TEST_F(method_tests, repeat_packed_accepts_the_largest_valid_count) {
        const std::size_t count = max_size_for(align(4)) / 5;
        const auto result = make(5, 4).repeat_packed(count);
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->size(), count * 5);
    }

    TEST_F(
        method_tests,
        repeat_packed_rejects_one_past_the_largest_valid_count
    ) {
        const std::size_t count = max_size_for(align(4)) / 5;
        expect_size_overflow(make(5, 4).repeat_packed(count + 1));
        expect_size_overflow(make(5, 4).repeat_packed(size_max));
    }

    // ── extend_packed ───────────────────────────────────────────────────────
    TEST_F(method_tests, extend_packed_examples) {
        static_assert(make(3, 1).extend_packed(make(4, 4))->size() == 7);

        EXPECT_EQ(make(3, 1).extend_packed(make(4, 4)).value(), make(7, 1));
        EXPECT_EQ(make(8, 8).extend_packed(make(1, 1)).value(), make(9, 8));
        EXPECT_EQ(make(0, 2).extend_packed(make(0, 64)).value(), make(0, 2));
    }

    TEST_F(method_tests, extend_packed_keeps_own_alignment) {
        // Unlike extend, the alignment of `next` is ignored.
        EXPECT_EQ(
            make(1, 1).extend_packed(make(1, 64))->get_alignment(),
            alignment()
        );
        EXPECT_EQ(
            make(1, 16).extend_packed(make(1, 2))->get_alignment(),
            align(16)
        );
    }

    TEST_F(method_tests, extend_packed_accepts_results_up_to_the_limit) {
        const std::size_t limit = max_size_for(align(4));
        const auto result = make(limit - 10, 4).extend_packed(make(10, 1));
        ASSERT_TRUE(result.has_value());
        EXPECT_EQ(result->size(), limit);
    }

    TEST_F(method_tests, extend_packed_rejects_results_past_the_limit) {
        const std::size_t limit = max_size_for(align(4));
        expect_size_overflow(make(limit - 10, 4).extend_packed(make(11, 1)));
        expect_size_overflow(make(max_size, 1).extend_packed(make(1, 1)));
        expect_size_overflow(
            make(max_size, 1).extend_packed(make(max_size, 1))
        );
    }

    // ── Errors in constant expressions ──────────────────────────────────────
    TEST_F(method_tests, errors_are_constexpr) {
        static_assert(is_size_overflow(make(max_size, 1).align_to(align(2))));
        static_assert(is_size_overflow(make(5, 4).repeat(size_max)));
        static_assert(is_size_overflow(make(max_size, 1).extend(make(1, 1))));
        static_assert(is_size_overflow(make(5, 4).repeat_packed(size_max)));
        static_assert(
            is_size_overflow(make(max_size, 1).extend_packed(make(1, 1)))
        );

        SUCCEED();
    }
} // namespace memory::layout_tests
