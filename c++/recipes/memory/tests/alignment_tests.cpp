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

// Google Test Includes
#include <gmock/gmock.h>
#include <gtest/gtest.h>

// Local Includes
#include <memory/alignment.hpp>

namespace memory::alignment_tests {
    namespace {
        // ── Test Fixtures ───────────────────────────────────────────────────
        class method_tests : public ::testing::Test {};

        class operator_tests : public ::testing::Test {};

        class static_method_tests : public ::testing::Test {};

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

        //static_assert(
            //powers_of_two.front() == 1
        //);
        //static_assert(
            //powers_of_two.back() ==
            //(std::numeric_limits<std::size_t>::max() / 2) + 1
        //);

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

        // ── Functions ───────────────────────────────────────────────────────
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

    // ════════════════════════════════════════════════════════════════════════
    // Static methods
    // ════════════════════════════════════════════════════════════════════════

    // ── Static Method Tests ─────────────────────────────────────────────────
    TEST_F(static_method_tests, construct_accepts_every_power_of_two) {
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            const auto result = alignment::construct(p);
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->value(), p);
        }
    }

    TEST_F(static_method_tests, construct_rejects_zero) {
        static_assert(!alignment::construct(std::size_t{0}).has_value());
        EXPECT_EQ(alignment::construct(std::size_t{0}), std::nullopt);
    }

    TEST_F(static_method_tests, construct_rejects_non_powers_of_two) {
        for (const std::size_t v : non_powers_of_two) {
            SCOPED_TRACE(v);
            EXPECT_EQ(alignment::construct(v), std::nullopt);
        }
    }

    TEST_F(static_method_tests, construct_rejects_neighbours_of_powers_of_two) {
        // p + 1 is only a power of two when p == 1, and p - 1 only when p == 2.
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            if (p != 1) {
                EXPECT_EQ(alignment::construct(p + 1), std::nullopt);
            }
            if (p != 2) {
                EXPECT_EQ(alignment::construct(p - 1), std::nullopt);
            }
        }
    }

    TEST_F(static_method_tests, construct_align_val_t_accepts_every_power_of_two) {
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            const auto result = alignment::construct(std::align_val_t{p});
            ASSERT_TRUE(result.has_value());
            EXPECT_EQ(result->value(), p);
        }
    }

    TEST_F(static_method_tests, construct_align_val_t_rejects_non_powers_of_two) {
        for (const std::size_t v : non_powers_of_two) {
            SCOPED_TRACE(v);
            EXPECT_EQ(alignment::construct(std::align_val_t{v}), std::nullopt);
        }
    }

    TEST_F(static_method_tests, construct_overloads_agree) {
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(
                alignment::construct(p),
                alignment::construct(std::align_val_t{p})
            );
        }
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

    TEST_F(static_method_tests, of_respects_alignas) {
        static_assert(alignment::of<over_aligned>().value() == 64);
        EXPECT_EQ(alignment::of<over_aligned>().value(), 64U);
    }

    TEST_F(static_method_tests, of_arrays_and_aggregates) {
        EXPECT_EQ(alignment::of<int[10]>(), alignment::of<int>());
        EXPECT_EQ(alignment::of<over_aligned[4]>(), alignment::of<over_aligned>());

        struct mixed { char c; double d; };
        EXPECT_EQ(alignment::of<mixed>(), alignment::of<double>());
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

    TEST_F(static_method_tests, of_val_uses_static_type) {
        // Unlike Rust's of_val on a dyn value, this can't see the dynamic
        // type. A derived object seen through a base reference reports the
        // base's alignment.
        const polymorphic_derived derived{};
        const polymorphic_base& base = derived;

        EXPECT_EQ(alignment::of_val(base), alignment::of<polymorphic_base>());
        EXPECT_EQ(alignment::of_val(derived).value(), 32U);
    }

    // ── Method Tests ────────────────────────────────────────────────────────
    TEST_F(method_tests, value) {
        static_assert(alignment().value() == 1);

        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(make(p).value(), p);
        }
    }

    TEST_F(method_tests, align_val) {
        static_assert(alignment().align_val() == std::align_val_t{1});

        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(make(p).align_val(), std::align_val_t{p});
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
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(std::size_t{1} << make(p).log2(), p);
        }
    }

    TEST_F(method_tests, mask) {
        static_assert(alignment().mask() == ~std::size_t{0});
        static_assert(make(8).mask() == ~std::size_t{7});

        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(make(p).mask(), ~(p - 1));
        }
    }

    TEST_F(method_tests, mask_clears_exactly_the_low_bits) {
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            const std::size_t m = make(p).mask();

            // The alignment's own bit, and every bit above it, is kept.
            EXPECT_EQ(m & p, p);
            // The number of cleared low bits equals log2.
            EXPECT_EQ(
                static_cast<std::size_t>(std::countr_zero(m)),
                make(p).log2()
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

        for (const std::size_t p : powers_of_two) {
            const std::size_t m = make(p).mask();
            for (const std::size_t x : samples) {
                SCOPED_TRACE(::testing::Message() << "p=" << p << " x=" << x);
                const std::size_t rounded = x & m;
                EXPECT_EQ(rounded % p, 0U);
                EXPECT_LE(rounded, x);
                EXPECT_LT(x - rounded, p);
            }
        }
    }

    // ── Operator Tests ──────────────────────────────────────────────────────
    TEST_F(operator_tests, default_constructor_is_one) {
        static_assert(alignment() == make(1));
        EXPECT_EQ(alignment().value(), 1U);
    }

    TEST_F(operator_tests, copy_and_move_preserve_value) {
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            const alignment original = make(p);

            const alignment copied(original);
            EXPECT_EQ(copied, original);

            alignment source = original;
            const alignment moved(std::move(source));
            EXPECT_EQ(moved, original);

            alignment copy_assigned;
            copy_assigned = original;
            EXPECT_EQ(copy_assigned, original);

            alignment move_assigned;
            alignment move_source = original;
            move_assigned = std::move(move_source);
            EXPECT_EQ(move_assigned, original);
        }
    }

    TEST_F(operator_tests, explicit_conversion_to_size_t) {
        static_assert(static_cast<std::size_t>(make(16)) == 16);

        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(static_cast<std::size_t>(make(p)), p);
        }
    }

    TEST_F(operator_tests, explicit_conversion_to_align_val_t) {
        static_assert(static_cast<std::align_val_t>(make(16)) == std::align_val_t{16});

        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(static_cast<std::align_val_t>(make(p)), std::align_val_t{p});
            EXPECT_EQ(static_cast<std::align_val_t>(make(p)), make(p).align_val());
        }
    }

    TEST_F(operator_tests, equality) {
        for (std::size_t i = 0; i < powers_of_two.size(); ++i) {
            for (std::size_t j = 0; j < powers_of_two.size(); ++j) {
                SCOPED_TRACE(::testing::Message() << "i=" << i << " j=" << j);
                const alignment a = make(powers_of_two[i]);
                const alignment b = make(powers_of_two[j]);
                EXPECT_EQ(a == b, i == j);
                EXPECT_EQ(a != b, i != j);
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

    TEST_F(operator_tests, std_max_and_min) {
        // Stands in for Rust's Alignment::max.
        EXPECT_EQ(std::max(make(4), make(16)), make(16));
        EXPECT_EQ(std::min(make(4), make(16)), make(4));
        EXPECT_EQ(
            std::ranges::max(powers_of_two | std::views::transform(make)),
            make(powers_of_two.back())
        );
    }

    TEST_F(operator_tests, usable_with_operator_new) {
        for (const std::size_t p : {std::size_t{1}, std::size_t{16}, std::size_t{64},
                                    std::size_t{256}, std::size_t{4096}}) {
            SCOPED_TRACE(p);
            const alignment a = make(p);
            constexpr std::size_t size = 100;

            void* ptr = ::operator new(size, static_cast<std::align_val_t>(a));
            ASSERT_NE(ptr, nullptr);
            EXPECT_EQ(reinterpret_cast<std::uintptr_t>(ptr) & ~a.mask(), 0U);
            ::operator delete(ptr, size, a.align_val());
        }
    }

    // ── Hash Tests ──────────────────────────────────────────────────────────
    TEST_F(hash_tests, matches_hash_of_value) {
        const std::hash<alignment> hasher;
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(hasher(make(p)), std::hash<std::size_t>{}(p));
        }
    }

    TEST_F(hash_tests, equal_alignments_hash_equal) {
        const std::hash<alignment> hasher;
        for (const std::size_t p : powers_of_two) {
            SCOPED_TRACE(p);
            EXPECT_EQ(hasher(make(p)), hasher(make(p)));
            EXPECT_EQ(hasher(make(p)), hasher(*alignment::construct(std::align_val_t{p})));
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

        for (const std::size_t p : powers_of_two) {
            set.insert(make(p));
        }
        EXPECT_EQ(set.size(), powers_of_two.size());
    }
} // namespace memory::alignment_tests
